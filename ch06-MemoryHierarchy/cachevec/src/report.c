#include <stdio.h>
#include "cachevec.h"

static double safe_ratio(double numerator, double denominator)
{
    if (denominator <= 0.0)
    {
        return 0.0;
    }

    return numerator / denominator;
}

void run_comparative_analysis(const AnalysisResults *results)
{
    double locality_impact = safe_ratio(results->stride_best.bandwidth_gbps,
                                        results->stride_worst.bandwidth_gbps);
    double unroll_impact = safe_ratio(results->unroll8.bandwidth_gbps,
                                      results->vector_add.bandwidth_gbps);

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

void run_reporting(const AnalysisResults *results)
{
    double locality_impact = safe_ratio(results->stride_best.bandwidth_gbps,
                                        results->stride_worst.bandwidth_gbps);
    double unroll_impact = safe_ratio(results->unroll8.bandwidth_gbps,
                                      results->vector_add.bandwidth_gbps);

    printf("\n");
    printf("Performance Report\n");
    printf("====================================================\n");
    printf("Kernel Summary\n");
    printf("%-20s %-15s %-15s\n", "Kernel", "Ops/sec", "GB/s");
    printf("----------------------------------------------------\n");
    printf("%-20s %-15.0f %-15.2f\n", "Vector Add", results->vector_add.operations_per_second,
           results->vector_add.bandwidth_gbps);
    printf("%-20s %-15.0f %-15.2f\n", "Vector Scale", results->vector_scale.operations_per_second,
           results->vector_scale.bandwidth_gbps);
    printf("%-20s %-15.0f %-15.2f\n", "Dot Product", results->dot_product.operations_per_second,
           results->dot_product.bandwidth_gbps);
    printf("%-20s %-15.0f %-15.2f\n", "Stride Best", results->stride_best.operations_per_second,
           results->stride_best.bandwidth_gbps);
    printf("%-20s %-15.0f %-15.2f\n", "Stride Worst", results->stride_worst.operations_per_second,
           results->stride_worst.bandwidth_gbps);
    printf("%-20s %-15.0f %-15.2f\n", "Unroll x8", results->unroll8.operations_per_second,
           results->unroll8.bandwidth_gbps);

    printf("\nExecutive Summary\n");
    printf("----------------------------------------------------\n");
    printf("- Sequential access delivered %.2f GB/s in the stride-best case.\n",
           results->stride_best.bandwidth_gbps);
    printf("- Poor locality delivered %.2f GB/s, a %.2fx decrease.\n",
           results->stride_worst.bandwidth_gbps, locality_impact);
    printf("- Unroll x8 improved vector-add bandwidth from %.2f to %.2f GB/s (%.2fx).\n",
           results->vector_add.bandwidth_gbps, results->unroll8.bandwidth_gbps,
           unroll_impact);

    if (locality_impact > unroll_impact)
    {
        printf("- Conclusion: memory locality was the dominant optimization factor.\n");
    }
    else
    {
        printf("- Conclusion: loop unrolling was the dominant optimization factor.\n");
    }
}

void run_optimization_recommendations(const AnalysisResults *results)
{
    const BenchmarkResult *best_unroll = &results->unroll2;

    if (results->unroll4.bandwidth_gbps > best_unroll->bandwidth_gbps)
    {
        best_unroll = &results->unroll4;
    }
    if (results->unroll8.bandwidth_gbps > best_unroll->bandwidth_gbps)
    {
        best_unroll = &results->unroll8;
    }

    printf("\n");
    printf("Optimization Recommendations\n");
    printf("====================================================\n");
    printf("1. Preserve contiguous, sequential access wherever possible.\n");
    printf("2. Avoid large strides and cache-destructive traversal patterns.\n");
    printf("3. Use %s as the preferred unrolled vector-add implementation.\n",
           best_unroll->name);
    printf("4. Add SIMD or compiler-assisted vectorization after confirming the hot kernel.\n");
    printf("5. Consider cache blocking for workloads that exceed cache capacity.\n");

    if (results->stride_worst.bandwidth_gbps > 0.0 &&
        results->stride_worst.bandwidth_gbps < results->stride_best.bandwidth_gbps)
    {
        printf("6. Prioritize layout and traversal changes before further loop tuning.\n");
    }
}

void print_performance_report(const AnalysisResults *results)
{
    run_reporting(results);
}

void print_optimization_recommendations(const AnalysisResults *results)
{
    run_optimization_recommendations(results);
}