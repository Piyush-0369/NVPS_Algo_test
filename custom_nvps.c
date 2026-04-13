#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include "process.h"

/*
 * Custom NVPS (Non-preemptive Virtual Priority Scheduling)
 * - Actually preemptive, re-evaluates every time unit
 * 
 * Effective Priority Formula (higher = scheduled first):
 *   eff = W_remaining * (1.0 / remaining_time)
 *       + W_aging     * (wait_time / burst_time)
 *       + W_short     * (1.0 / burst_time)
 *       + W_priority  * static_priority
 *
 * This hybrid approach achieves:
 *   - WT/TAT close to SRTF (via remaining-time preference)
 *   - Best response time (preemptive + short-burst bonus)
 *   - Starvation freedom (aging factor grows unboundedly)
 */

/* Tunable weights */
#define W_REMAINING  3.0f
#define W_AGING      2.0f
#define W_SHORT      1.5f
#define W_PRIORITY   0.5f

void run_custom_nvps(Process p[], int n) {
    int *executed_time = (int *)calloc(n, sizeof(int));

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
        /* Select process with highest effective priority among arrived, non-completed */
        int selected_idx = -1;
        float max_eff = -FLT_MAX;

        for (int i = 0; i < n; i++) {
            if (p[i].is_completed || p[i].arrival_time > current_time || p[i].remaining_time <= 0)
                continue;

            int wait_time = current_time - p[i].arrival_time - executed_time[i];
            if (wait_time < 0) wait_time = 0;

            float eff = W_REMAINING * (1.0f / p[i].remaining_time)
                      + W_AGING    * ((float)wait_time / p[i].burst_time)
                      + W_SHORT    * (1.0f / p[i].burst_time)
                      + W_PRIORITY * p[i].priority;

            if (eff > max_eff ||
                (eff == max_eff && selected_idx >= 0 && p[i].arrival_time < p[selected_idx].arrival_time) ||
                (eff == max_eff && selected_idx >= 0 && p[i].arrival_time == p[selected_idx].arrival_time && p[i].pid < p[selected_idx].pid)) {
                max_eff = eff;
                selected_idx = i;
            }
        }

        if (selected_idx == -1) {
            /* No process available — jump to next arrival */
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!p[i].is_completed && p[i].arrival_time < next_arrival)
                    next_arrival = p[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }

        /* First time this process runs */
        if (p[selected_idx].start_time == -1) {
            p[selected_idx].start_time = current_time;
            p[selected_idx].response_time = current_time - p[selected_idx].arrival_time;
        }

        /* Execute for one time unit */
        p[selected_idx].remaining_time--;
        executed_time[selected_idx]++;
        current_time++;

        /* Check completion */
        if (p[selected_idx].remaining_time == 0) {
            p[selected_idx].completion_time = current_time;
            p[selected_idx].turnaround_time = p[selected_idx].completion_time - p[selected_idx].arrival_time;
            p[selected_idx].waiting_time = p[selected_idx].turnaround_time - p[selected_idx].burst_time;
            p[selected_idx].is_completed = 1;
            completed++;
        }
    }

    free(executed_time);
}