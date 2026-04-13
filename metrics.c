#include "metrics.h"
#include <stdlib.h>

Result compute_metrics(Process p[], int n) {
    Result res = {0.0, 0.0, 0.0, 0.0, 0.0};
    double total_wt = 0, total_tat = 0, total_rt = 0;
    int total_burst = 0;
    int max_ct = 0;
    int min_at = p[0].arrival_time;

    for (int i = 0; i < n; i++) {
        total_wt += p[i].waiting_time;
        total_tat += p[i].turnaround_time;
        total_rt += p[i].response_time;
        total_burst += p[i].burst_time;
        if (p[i].completion_time > max_ct)
            max_ct = p[i].completion_time;
        if (p[i].arrival_time < min_at)
            min_at = p[i].arrival_time;
    }

    res.avg_wt = total_wt / n;
    res.avg_tat = total_tat / n;
    res.avg_rt = total_rt / n;

    int total_time = max_ct - min_at;
    if (total_time > 0) {
        res.cpu_util = ((double)total_burst / total_time) * 100.0;
        res.throughput = (double)n / total_time;
    }

    return res;
}
