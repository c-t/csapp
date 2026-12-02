# bwbench Design

## Architecture

```text
Timer
   |
   v
+----------------+
| Sequential     |
| Benchmark      |
+----------------+
   |
   v
+----------------+
| Stride         |
| Benchmark      |
+----------------+
   |
   v
+----------------+
| Random         |
| Benchmark      |
+----------------+
   |
   v
+----------------+
| memcpy         |
| Benchmark      |
+----------------+
   |
   v
+----------------+
| Reporting      |
+----------------+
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