#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <float.h>
#include "process.h"

/*
 * NVPS-Decay: Normalized Variable Priority Scheduling with Decay
 *
 * Extension of NVPS that adds an explicit DECAY term penalizing processes
 * that have already consumed significant CPU time. This improves fairness
 * by forcing the scheduler to periodically yield the CPU from long-running
 * processes, even if their remaining time is short.
 *
 * Effective Priority Formula:
 *   eff = W_REMAINING * (1.0 / remaining_time)
 *       + W_AGING     * (wait_time / burst_time)
 *       + W_SHORT     * (1.0 / burst_time)
 *       + W_PRIORITY  * static_priority
 *       - W_DECAY     * (executed_time / burst_time)    <-- NEW
 *
 * Decay Term Explanation:
 *   - The decay factor (executed_time / burst_time) measures what fraction
 *     of its total work a process has already completed.
 *   - A process that has consumed 80% of its burst gets a penalty of
 *     W_DECAY * 0.8, reducing its effective priority.
 *   - This counteracts the remaining-time factor's tendency to "lock in"
 *     a nearly-complete process, giving other waiting processes a chance.
 *
 * Fairness vs Efficiency Trade-off:
 *   - WITHOUT decay: NVPS strongly favors nearly-complete processes
 *     (via 1/remaining), which minimizes WT but can cause short bursts
 *     of starvation for newly arrived processes.
 *   - WITH decay: The penalty on executed time creates more frequent
 *     preemption of long-running processes, improving fairness and RT
 *     at a slight cost to WT/TAT.
 *   - W_DECAY = 1.0 provides a moderate balance. Increase for more
 *     fairness; decrease for more efficiency.
 */

/* Tunable weights — identical to NVPS except for W_DECAY */
#define W_REMAINING  3.0f
#define W_AGING      2.0f
#define W_SHORT      1.5f
#define W_PRIORITY   0.5f
#define W_DECAY      1.0f   /* NEW: decay penalty for consumed CPU time */

void run_custom_nvps_decay(Process p[], int n) {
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

            /* Guard against division by zero */
            if (p[i].burst_time <= 0) continue;

            int wait_time = current_time - p[i].arrival_time - executed_time[i];
            if (wait_time < 0) wait_time = 0;

            /* ================================================================
             * MODIFIED FORMULA — NVPS-Decay
             *
             * Original NVPS:
             *   eff = W_REMAINING/rem + W_AGING*(wait/burst)
             *       + W_SHORT/burst   + W_PRIORITY*priority
             *
             * NVPS-Decay adds:
             *       - W_DECAY * (executed_time / burst_time)
             *
             * The decay term penalizes processes proportional to the fraction
             * of their burst they have already consumed, encouraging the
             * scheduler to share CPU more equitably.
             * ================================================================ */
            float eff_no_decay = W_REMAINING * (1.0f / p[i].remaining_time)
                               + W_AGING    * ((float)wait_time / p[i].burst_time)
                               + W_SHORT    * (1.0f / p[i].burst_time)
                               + W_PRIORITY * p[i].priority;

            float decay_penalty = W_DECAY * ((float)executed_time[i] / p[i].burst_time);

            float eff = eff_no_decay - decay_penalty;

#ifdef NVPS_DEBUG
            /* Debug output: compare priorities with and without decay */
            printf("[t=%d] P%d: eff_no_decay=%.3f, decay=%.3f, eff_final=%.3f "
                   "(rem=%d, wait=%d, exec=%d)\n",
                   current_time, p[i].pid, eff_no_decay, decay_penalty, eff,
                   p[i].remaining_time, wait_time, executed_time[i]);
#endif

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
