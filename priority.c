#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "process.h"

static void apply_aging(Process p[], int n, int current_time, int running_idx) {
    for (int i = 0; i < n; i++) {
        if (i != running_idx && !p[i].is_completed &&
            p[i].arrival_time <= current_time && p[i].remaining_time > 0) {
            if (p[i].priority > 0)
                p[i].priority -= 1;
        }
    }
}

void run_priority(Process p[], int n, int preemptive, int aging) {
    int *original_priority = (int *)malloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) {
        original_priority[i] = p[i].priority;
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
        int idx = -1;
        int best_priority = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (!p[i].is_completed && p[i].arrival_time <= current_time && p[i].remaining_time > 0) {
                if (p[i].priority < best_priority ||
                    (p[i].priority == best_priority && idx >= 0 && p[i].arrival_time < p[idx].arrival_time) ||
                    (p[i].priority == best_priority && idx >= 0 && p[i].arrival_time == p[idx].arrival_time && p[i].pid < p[idx].pid)) {
                    best_priority = p[i].priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!p[i].is_completed && p[i].arrival_time < next_arrival)
                    next_arrival = p[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }

        if (preemptive) {
            if (p[idx].start_time == -1) {
                p[idx].start_time = current_time;
                p[idx].response_time = current_time - p[idx].arrival_time;
            }

            p[idx].remaining_time--;
            current_time++;
            if (aging) apply_aging(p, n, current_time, idx);

            if (p[idx].remaining_time == 0) {
                p[idx].completion_time = current_time;
                p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
                p[idx].waiting_time = p[idx].turnaround_time - p[idx].burst_time;
                p[idx].is_completed = 1;
                completed++;
            }
        } else {
            p[idx].start_time = current_time;
            p[idx].response_time = current_time - p[idx].arrival_time;

            while (p[idx].remaining_time > 0) {
                p[idx].remaining_time--;
                current_time++;
                if (aging) apply_aging(p, n, current_time, idx);
            }

            p[idx].completion_time = current_time;
            p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
            p[idx].waiting_time = p[idx].turnaround_time - p[idx].burst_time;
            p[idx].is_completed = 1;
            completed++;
        }
    }

    free(original_priority);
}
