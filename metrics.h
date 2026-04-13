#ifndef METRICS_H
#define METRICS_H

#include "process.h"

typedef struct {
    double avg_wt;
    double avg_tat;
    double avg_rt;
    double cpu_util;
    double throughput;
} Result;

Result compute_metrics(Process p[], int n);

#endif // METRICS_H
