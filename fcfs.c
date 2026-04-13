#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "process.h"

void run_fcfs(Process p[], int n) {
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
        int idx = -1;
        int min_arrival = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (!p[i].is_completed && p[i].arrival_time <= current_time) {
                if (p[i].arrival_time < min_arrival ||
                    (p[i].arrival_time == min_arrival && p[i].pid < p[idx].pid)) {
                    min_arrival = p[i].arrival_time;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            /* Jump to next arrival */
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!p[i].is_completed && p[i].arrival_time < next_arrival)
                    next_arrival = p[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }

        p[idx].start_time = current_time;
        p[idx].response_time = current_time - p[idx].arrival_time;

        current_time += p[idx].burst_time;
        p[idx].completion_time = current_time;
        p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
        p[idx].waiting_time = p[idx].turnaround_time - p[idx].burst_time;
        p[idx].is_completed = 1;
        completed++;
    }
}
