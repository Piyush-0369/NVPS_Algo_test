#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "process.h"
#include "metrics.h"

/* Function declarations for algorithms */
void run_fcfs(Process p[], int n);
void run_sjf(Process p[], int n);
void run_srtf(Process p[], int n);
void run_round_robin(Process p[], int n, int time_quantum);
void run_priority(Process p[], int n, int preemptive, int aging);
void run_custom_nvps(Process p[], int n);
void run_custom_nvps_decay(Process p[], int n);
void run_custom_nvps_v2(Process p[], int n);
void run_custom_q_nvps(Process p[], int n);

static void initialize_processes(Process p[], int n, int *at, int *bt, int *pr) {
    for (int i = 0; i < n; i++) {
        p[i].pid = i + 1;
        p[i].arrival_time = at[i];
        p[i].burst_time = bt[i];
        p[i].priority = pr[i];
        p[i].remaining_time = bt[i];
        p[i].start_time = -1;
        p[i].completion_time = 0;
        p[i].waiting_time = 0;
        p[i].turnaround_time = 0;
        p[i].response_time = -1;
        p[i].is_completed = 0;
    }
}

static void write_result(FILE *fp, const char *name, Result *res) {
    fprintf(fp, "Algorithm: %s\n", name);
    fprintf(fp, "Avg Waiting Time     : %.2f\n", res->avg_wt);
    fprintf(fp, "Avg Turnaround Time  : %.2f\n", res->avg_tat);
    fprintf(fp, "Avg Response Time    : %.2f\n", res->avg_rt);
    fprintf(fp, "CPU Utilization (%%)  : %.2f\n", res->cpu_util);
    fprintf(fp, "Throughput           : %.2f\n\n---\n\n", res->throughput);
    fflush(fp);
}

int main(int argc, char *argv[]) {
    const char *input_file = (argc > 1) ? argv[1] : "input.txt";
    const char *output_file = (argc > 2) ? argv[2] : "benchmark_output.txt";

    FILE *fp = fopen(input_file, "r");
    if (!fp) {
        fprintf(stderr, "Error opening input file %s\n", input_file);
        return 1;
    }

    int n;
    fscanf(fp, "%d", &n);
    int *arrival_time = malloc(n * sizeof(int));
    int *burst_time = malloc(n * sizeof(int));
    int *priority_arr = malloc(n * sizeof(int));
    for (int i = 0; i < n; i++)
        fscanf(fp, "%d %d %d", &arrival_time[i], &burst_time[i], &priority_arr[i]);
    fclose(fp);

    Process *original = malloc(n * sizeof(Process));
    initialize_processes(original, n, arrival_time, burst_time, priority_arr);

    fp = fopen(output_file, "w");
    if (!fp) {
        fprintf(stderr, "Error opening output file %s\n", output_file);
        free(arrival_time); free(burst_time); free(priority_arr); free(original);
        return 1;
    }

    fprintf(fp, "========================================\n");
    fprintf(fp, "CPU SCHEDULING BENCHMARK RESULTS\n");
    fprintf(fp, "================================\n\n");

    Result results[9];
    Process *temp = malloc(n * sizeof(Process));
    const char *names[9] = {"FCFS", "SJF", "SRTF", "Round Robin", "Priority", "NVPS", "NVPS-Decay", "NVPS-v2", "Q-NVPS"};

    /* FCFS */
    memcpy(temp, original, n * sizeof(Process));
    run_fcfs(temp, n);
    results[0] = compute_metrics(temp, n);
    write_result(fp, names[0], &results[0]);

    /* SJF */
    memcpy(temp, original, n * sizeof(Process));
    run_sjf(temp, n);
    results[1] = compute_metrics(temp, n);
    write_result(fp, names[1], &results[1]);

    /* SRTF */
    memcpy(temp, original, n * sizeof(Process));
    run_srtf(temp, n);
    results[2] = compute_metrics(temp, n);
    write_result(fp, names[2], &results[2]);

    /* Round Robin (quantum=2) */
    memcpy(temp, original, n * sizeof(Process));
    run_round_robin(temp, n, 2);
    results[3] = compute_metrics(temp, n);
    write_result(fp, names[3], &results[3]);

    /* Priority (preemptive, no aging) */
    memcpy(temp, original, n * sizeof(Process));
    run_priority(temp, n, 1, 0);
    results[4] = compute_metrics(temp, n);
    write_result(fp, names[4], &results[4]);

    /* NVPS */
    memcpy(temp, original, n * sizeof(Process));
    run_custom_nvps(temp, n);
    results[5] = compute_metrics(temp, n);
    write_result(fp, names[5], &results[5]);

    /* NVPS-Decay */
    memcpy(temp, original, n * sizeof(Process));
    run_custom_nvps_decay(temp, n);
    results[6] = compute_metrics(temp, n);
    write_result(fp, names[6], &results[6]);

    /* NVPS-v2 */
    memcpy(temp, original, n * sizeof(Process));
    run_custom_nvps_v2(temp, n);
    results[7] = compute_metrics(temp, n);
    write_result(fp, names[7], &results[7]);

    /* Q-NVPS */
    memcpy(temp, original, n * sizeof(Process));
    run_custom_q_nvps(temp, n);
    results[8] = compute_metrics(temp, n);
    write_result(fp, names[8], &results[8]);

    /* Comparison table */
    fprintf(fp, "========================================\n");
    fprintf(fp, "FINAL COMPARISON\n");
    fprintf(fp, "================\n\n");
    fprintf(fp, "## Algorithm   WT    TAT    RT    CPU%%    THR\n\n");

    const char *short_names[9] = {"FCFS", "SJF", "SRTF", "RR", "PRIORITY", "NVPS", "NVPS-DECAY", "NVPS-V2", "Q-NVPS"};
    for (int i = 0; i < 9; i++)
        fprintf(fp, "%-12s %.2f %.2f %.2f %.2f %.2f\n",
                short_names[i], results[i].avg_wt, results[i].avg_tat,
                results[i].avg_rt, results[i].cpu_util, results[i].throughput);

    fclose(fp);
    printf("Benchmark completed. Results written to %s\n", output_file);

    free(temp);
    free(original);
    free(arrival_time);
    free(burst_time);
    free(priority_arr);
    return 0;
}
