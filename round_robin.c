#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "process.h"

void run_round_robin(Process p[], int n, int time_quantum) {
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

    /* Use 2*n to handle re-enqueue safely */
    int queue_cap = n * 2;
    int *queue = (int *)malloc(sizeof(int) * queue_cap);
    int front = 0, rear = 0;
    int queue_count = 0;
    int *in_queue = (int *)calloc(n, sizeof(int));

    while (completed < n) {
        /* Enqueue newly arrived processes */
        for (int i = 0; i < n; i++) {
            if (!p[i].is_completed && !in_queue[i] && p[i].arrival_time <= current_time) {
                queue[rear] = i;
                rear = (rear + 1) % queue_cap;
                in_queue[i] = 1;
                queue_count++;
            }
        }

        if (queue_count == 0) {
            int next_arrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!p[i].is_completed && p[i].arrival_time < next_arrival)
                    next_arrival = p[i].arrival_time;
            }
            current_time = next_arrival;
            continue;
        }

        int idx = queue[front];
        front = (front + 1) % queue_cap;
        queue_count--;

        if (p[idx].start_time == -1) {
            p[idx].start_time = current_time;
            p[idx].response_time = current_time - p[idx].arrival_time;
        }

        int exec_time = (p[idx].remaining_time < time_quantum) ? p[idx].remaining_time : time_quantum;

        for (int t = 0; t < exec_time; t++) {
            p[idx].remaining_time--;
            current_time++;

            /* Enqueue processes arriving during this quantum */
            for (int i = 0; i < n; i++) {
                if (!p[i].is_completed && !in_queue[i] && p[i].arrival_time <= current_time) {
                    queue[rear] = i;
                    rear = (rear + 1) % queue_cap;
                    in_queue[i] = 1;
                    queue_count++;
                }
            }
        }

        if (p[idx].remaining_time == 0) {
            p[idx].completion_time = current_time;
            p[idx].turnaround_time = p[idx].completion_time - p[idx].arrival_time;
            p[idx].waiting_time = p[idx].turnaround_time - p[idx].burst_time;
            p[idx].is_completed = 1;
            in_queue[idx] = 0;
            completed++;
        } else {
            queue[rear] = idx;
            rear = (rear + 1) % queue_cap;
            queue_count++;
        }
    }

    free(queue);
    free(in_queue);
}
