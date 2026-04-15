#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include "process.h"

#define ALPHA 2.0f
#define BETA 3.0f
#define GAMMA 1.0f
#define TIME_QUANTUM 3
#define PREEMPT_THRESHOLD 0.7f

static float compute_q_nvps_priority(Process p[], int idx, int current_time, int executed_time[]) {
    if (p[idx].is_completed || p[idx].arrival_time > current_time ||
        p[idx].remaining_time <= 0 || p[idx].burst_time <= 0) {
        return -FLT_MAX;
    }

    int wait_time = current_time - p[idx].arrival_time - executed_time[idx];
    if (wait_time < 0)
        wait_time = 0;

    /*
     * E_i(t) = alpha * (W_i / B_i)
     *        + beta  * (1 / R_i)
     *        - gamma * (X_i / B_i)
     */
    return ALPHA * ((float)wait_time / p[idx].burst_time)
         + BETA  * (1.0f / p[idx].remaining_time)
         - GAMMA * ((float)executed_time[idx] / p[idx].burst_time);
}

static int has_better_tie(Process p[], int candidate, int current) {
    if (current < 0)
        return 1;
    if (p[candidate].arrival_time != p[current].arrival_time)
        return p[candidate].arrival_time < p[current].arrival_time;
    return p[candidate].pid < p[current].pid;
}

static int select_q_nvps_process(Process p[], int n, int current_time, int executed_time[],
                                 float *selected_priority) {
    int selected_idx = -1;
    float best_priority = -FLT_MAX;

    for (int i = 0; i < n; i++) {
        float priority = compute_q_nvps_priority(p, i, current_time, executed_time);
        if (priority == -FLT_MAX)
            continue;

        if (priority > best_priority ||
            (priority == best_priority && has_better_tie(p, i, selected_idx))) {
            best_priority = priority;
            selected_idx = i;
        }
    }

    if (selected_priority)
        *selected_priority = best_priority;

    return selected_idx;
}

static int append_gantt(int **gantt, int *gantt_size, int *gantt_cap, int pid) {
    if (*gantt_size == *gantt_cap) {
        int new_cap = (*gantt_cap == 0) ? 32 : *gantt_cap * 2;
        int *new_gantt = (int *)realloc(*gantt, new_cap * sizeof(int));
        if (!new_gantt)
            return 0;
        *gantt = new_gantt;
        *gantt_cap = new_cap;
    }

    (*gantt)[(*gantt_size)++] = pid;
    return 1;
}

void run_custom_q_nvps(Process p[], int n) {
    int *executed_time = (int *)calloc(n, sizeof(int));
    int *gantt = NULL;
    int gantt_size = 0;
    int gantt_cap = 0;
    int context_switches = 0;
    int last_pid = -2;

    if (!executed_time) {
        fprintf(stderr, "Memory allocation failed\n");
        return;
    }

    for (int i = 0; i < n; i++) {
        p[i].remaining_time = p[i].burst_time;
        p[i].start_time = -1;
        p[i].completion_time = 0;
        p[i].waiting_time = 0;
        p[i].turnaround_time = 0;
        p[i].response_time = -1;
        p[i].is_completed = 0;
    }

    int current_time = 0;
    int completed = 0;

    while (completed < n) {
        float current_priority = -FLT_MAX;
        int selected_idx = select_q_nvps_process(p, n, current_time, executed_time, &current_priority);

        if (selected_idx == -1) {
            if (!append_gantt(&gantt, &gantt_size, &gantt_cap, -1)) {
                fprintf(stderr, "Memory allocation failed\n");
                free(gantt);
                free(executed_time);
                return;
            }
            last_pid = -1;
            current_time++;
            continue;
        }

        if (last_pid >= 0 && last_pid != p[selected_idx].pid)
            context_switches++;

        int quantum_used = 0;
        int should_reschedule = 0;

        while (quantum_used < TIME_QUANTUM && !should_reschedule) {
            if (p[selected_idx].start_time == -1) {
                p[selected_idx].start_time = current_time;
                p[selected_idx].response_time = current_time - p[selected_idx].arrival_time;
            }

            if (!append_gantt(&gantt, &gantt_size, &gantt_cap, p[selected_idx].pid)) {
                fprintf(stderr, "Memory allocation failed\n");
                free(gantt);
                free(executed_time);
                return;
            }

            p[selected_idx].remaining_time--;
            executed_time[selected_idx]++;
            current_time++;
            quantum_used++;
            last_pid = p[selected_idx].pid;

            if (p[selected_idx].remaining_time == 0) {
                p[selected_idx].completion_time = current_time;
                p[selected_idx].turnaround_time =
                    p[selected_idx].completion_time - p[selected_idx].arrival_time;
                p[selected_idx].waiting_time =
                    p[selected_idx].turnaround_time - p[selected_idx].burst_time;
                p[selected_idx].is_completed = 1;
                completed++;
                should_reschedule = 1;
                continue;
            }

            current_priority =
                compute_q_nvps_priority(p, selected_idx, current_time, executed_time);

            /*
             * The quantum is only an upper bound. Recompute every time unit and
             * preempt early when another process is significantly better.
             */
            float challenger_priority = -FLT_MAX;
            int challenger_idx =
                select_q_nvps_process(p, n, current_time, executed_time, &challenger_priority);

            if (challenger_idx >= 0 && challenger_idx != selected_idx &&
                challenger_priority > current_priority + PREEMPT_THRESHOLD) {
                should_reschedule = 1;
            }
        }
    }

#ifndef NVPS_SILENT
    double total_wt = 0.0;
    double total_tat = 0.0;
    double total_rt = 0.0;

    printf("\nGantt Chart:\n");
    for (int i = 0; i < gantt_size; i++) {
        if (gantt[i] == -1)
            printf("| Idle ");
        else
            printf("| P%d ", gantt[i]);
    }
    printf("|\n");

    printf("0");
    for (int i = 1; i <= gantt_size; i++)
        printf(" %d", i);
    printf("\n\n");

    printf("Process Table:\n");
    printf("PID\tAT\tBT\tCT\tTAT\tWT\tRT\n");
    for (int i = 0; i < n; i++) {
        total_wt += p[i].waiting_time;
        total_tat += p[i].turnaround_time;
        total_rt += p[i].response_time;

        printf("P%d\t%d\t%d\t%d\t%d\t%d\t%d\n",
               p[i].pid,
               p[i].arrival_time,
               p[i].burst_time,
               p[i].completion_time,
               p[i].turnaround_time,
               p[i].waiting_time,
               p[i].response_time);
    }

    printf("\nAverages:\n");
    printf("Average Waiting Time    : %.2f\n", total_wt / n);
    printf("Average Turnaround Time : %.2f\n", total_tat / n);
    printf("Average Response Time   : %.2f\n", total_rt / n);
    printf("Context Switches        : %d\n", context_switches);
#endif

    free(gantt);
    free(executed_time);
}
