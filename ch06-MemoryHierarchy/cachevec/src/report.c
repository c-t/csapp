#include <stdio.h>
#include "cachevec.h"

void run_comparative_analysis(const AnalysisResults *results)
{
    double locality_impact = results->stride_best.bandwidth_gbps / results->stride_worst.bandwidth_gbps;
    double unroll_impact = results->unroll8.bandwidth_gbps / results->vector_add.bandwidth_gbps;

    printf("\n");
    printf("Comparative Analysis\n");
    printf("====================================================\n");
    printf("%-20s %-15s\n", "Metric", "Value");
    printf("----------------------------------------------------\n");
    printf("%-20s %-15.2f\n", "Vector Add", results->vector_add.bandwidth_gbps);
    printf("%-20s %-15.2f\n", "Stride Best", results->stride_best.bandwidth_gbps);
    printf("%-20s %-15.2f\n", "Stride Worst", results->stride_worst.bandwidth_gbps);
    printf("%-20s %-15.2f\n", "Unroll x2", results->unroll2.bandwidth_gbps);
    printf("%-20s %-15.2f\n", "Unroll x4", results->unroll4.bandwidth_gbps);
    printf("%-20s %-15.2f\n", "Unroll x8", results->unroll8.bandwidth_gbps);
    printf("\n");

    printf("Optimization Impact\n");
    printf("----------------------------------------------------\n");
    printf("Locality Impact : %.2fx\n", locality_impact);
    printf("Unroll Impact   : %.2fx\n", unroll_impact);

    if (locality_impact > unroll_impact)
    {
        printf("Locality produced the larger optimization benefit.\n");
    }
    else
    {
        printf("Loop unrolling produced the larger optimization benefit.\n");
    }
}