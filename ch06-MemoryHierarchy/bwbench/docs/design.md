# bwbench Design

## Architecture

# Current Architecture

```text
Timer
   ↓
Sequential Benchmark
   ↓
Stride Benchmark
   ↓
Random Benchmark
   ↓
memcpy Benchmark
   ↓
Comparative Analysis
   ↓
Reporting
```

## Planned Components

### Timer

Responsibilities:

- Time measurement
- Throughput calculations

### Sequential Benchmark

Responsibilities:

- Streaming-access measurement
- Maximum bandwidth estimation

### Stride Benchmark

Responsibilities:

- Measure stride impact
- Evaluate cache efficiency

### Random Benchmark

Responsibilities:

- Measure locality degradation
- Estimate random-access costs

### memcpy Benchmark

Responsibilities:

- Measure optimized copy performance

### Reporting

Responsibilities:

- Aggregate benchmark results
- Present findings
- Generate recommendations

## Timing Infrastructure

Responsibilities:

- Time measurement
- Bandwidth calculation
- Benchmark result storage
- Benchmark result reporting

Outputs:

- Elapsed time
- Bytes processed
- Bandwidth

## Sequential Benchmark

Responsibilities:

- Measure read bandwidth
- Measure write bandwidth
- Measure copy bandwidth
- Establish streaming baseline

Outputs:

- Read bandwidth
- Write bandwidth
- Read/write bandwidth

## Stride Benchmark

Responsibilities:

- Test multiple stride sizes
- Measure bandwidth degradation
- Evaluate spatial locality
- Analyze cache-line utilization

Inputs:

- Array size
- Stride size

Outputs:

- Throughput measurements
- Stride comparison results

## Random Benchmark

Responsibilities:

- Generate randomized access order
- Measure random access bandwidth
- Evaluate locality loss
- Demonstrate prefetcher limitations

Inputs:

- Array size

Outputs:

- Random-access throughput
- Random-access bandwidth

## memcpy Benchmark

Responsibilities:

- Measure library copy bandwidth
- Evaluate optimized memory transfers
- Establish practical throughput limits
- Compare against manual implementations

Inputs:

- Source buffer
- Destination buffer

Outputs:

- Copy bandwidth
- Throughput measurements

## Comparative Analysis

Responsibilities:

- Aggregate benchmark results
- Rank benchmark performance
- Identify best and worst cases
- Quantify locality effects

Inputs:

- Sequential benchmark results
- Stride benchmark results
- Random benchmark results
- memcpy benchmark results

Outputs:

- Comparison tables
- Locality impact metrics
- Performance rankings