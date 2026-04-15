#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include "process.h"

#define ALPHA 2.0f
#define BETA  3.0f
#define GAMMA 1.0f

void run_custom_nvps_v2(Process p[], int n) {
    int *executed_time = (int *)calloc(n, sizeof(int));
    int *gantt = NULL;
    int gantt_size = 0;
    int gantt_cap = 0;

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
        int selected_idx = -1;
        float best_priority = -FLT_MAX;

        for (int i = 0; i < n; i++) {
            if (p[i].is_completed || p[i].arrival_time > current_time || p[i].remaining_time <= 0)
                continue;
            if (p[i].burst_time <= 0)
                continue;

            int wait_time = current_time - p[i].arrival_time - executed_time[i];
            if (wait_time < 0)
                wait_time = 0;

            /*
             * E_i(t) = alpha * (W_i / B_i)
             *        + beta  * (1 / R_i)
             *        - gamma * (X_i / B_i)
             */
            float priority = ALPHA * ((float)wait_time / p[i].burst_time)
                           + BETA  * (1.0f / p[i].remaining_time)
                           - GAMMA * ((float)executed_time[i] / p[i].burst_time);

            if (priority > best_priority ||
                (priority == best_priority && selected_idx >= 0 &&
                 p[i].arrival_time < p[selected_idx].arrival_time) ||
                (priority == best_priority && selected_idx >= 0 &&
                 p[i].arrival_time == p[selected_idx].arrival_time &&
                 p[i].pid < p[selected_idx].pid)) {
                best_priority = priority;
                selected_idx = i;
            }
        }

        if (gantt_size == gantt_cap) {
            int new_cap = (gantt_cap == 0) ? 32 : gantt_cap * 2;
            int *new_gantt = (int *)realloc(gantt, new_cap * sizeof(int));
            if (!new_gantt) {
                fprintf(stderr, "Memory allocation failed\n");
                free(gantt);
                free(executed_time);
                return;
            }
            gantt = new_gantt;
            gantt_cap = new_cap;
        }

        if (selected_idx == -1) {
            gantt[gantt_size++] = -1;
            current_time++;
            continue;
        }

        if (p[selected_idx].start_time == -1) {
            p[selected_idx].start_time = current_time;
            p[selected_idx].response_time = current_time - p[selected_idx].arrival_time;
        }

        gantt[gantt_size++] = p[selected_idx].pid;
        p[selected_idx].remaining_time--;
        executed_time[selected_idx]++;
        current_time++;

        if (p[selected_idx].remaining_time == 0) {
            p[selected_idx].completion_time = current_time;
            p[selected_idx].turnaround_time =
                p[selected_idx].completion_time - p[selected_idx].arrival_time;
            p[selected_idx].waiting_time =
                p[selected_idx].turnaround_time - p[selected_idx].burst_time;
            p[selected_idx].is_completed = 1;
            completed++;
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
#endif

    free(gantt);
    free(executed_time);
}
