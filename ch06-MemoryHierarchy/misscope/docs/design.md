# misscope Design

## Architecture

```text
Memory Trace
     |
     v
+----------------+
| Trace Parser   |
+----------------+
     |
     v
+----------------+
| Cache Engine   |
+----------------+
     |
     v
+----------------+
| Miss Classifier|
+----------------+
     |
     v
+----------------+
| Working Set    |
| Analyzer       |
+----------------+
     |
     v
+----------------+
| Reuse Distance |
+----------------+
     |
     v
+----------------+
| Hotspot Engine |
+----------------+
     |
     v
+----------------+
| Reporter       |
+----------------+
```

## Modules

### Trace Parser

Responsible for:

- Reading traces
- Parsing operations
- Input validation

---

### Cache Engine

Responsible for:

- Cache lookup
- Cache insertion
- Statistics collection

---
## Miss Classifier

Responsible for:

- Tracking previously seen blocks
- Identifying compulsory misses
- Identifying conflict misses
- Generating miss breakdowns

Current Classification:

```text
MISS_NONE
MISS_COMPULSORY
MISS_CONFLICT
MISS_CAPACITY
```

Capacity miss detection will be fully implemented during Phase 4.

---

### Working Set Analyzer

Responsible for:

- Unique-address tracking
- Working-set measurement

---

### Reuse Distance Analyzer

Responsible for:

- Temporal-locality analysis
- Stack-distance estimation

---

### Hotspot Detector

Responsible for:

- Frequently missed addresses
- Expensive access patterns

---

### Report Generator

Responsible for:

- Statistics
- Summaries
- Recommendations

## Working Set Analyzer

Responsibilities:

- Track unique addresses
- Track unique cache blocks
- Compute working-set size
- Measure cache pressure
- Estimate capacity risk

Outputs:

- Unique addresses
- Unique blocks
- Working-set bytes
- Cache-capacity bytes
- Pressure ratio
- Risk level

## Reuse Distance Analyzer

Responsibilities:

- Detect block reuse
- Measure reuse distances
- Track reuse frequency
- Estimate temporal locality
- Generate locality metrics

Outputs:

- Reuse count
- Average reuse distance
- Maximum reuse distance
- Locality score

## Hotspot Detector

Responsibilities:

- Track address frequencies
- Track cache-block frequencies
- Detect heavily-used memory regions
- Identify dominant cache blocks
- Generate hotspot statistics

Outputs:

- Hottest address
- Address frequency
- Hottest block
- Block frequency

## Reporting Engine

Responsibilities:

- Consolidate results
- Classify workloads
- Present analysis summaries
- Generate structured reports

Outputs:

- Workload summary
- Analysis summary
- Performance report

## Recommendation Engine

Responsibilities:

- Interpret profiler results
- Generate optimization guidance
- Identify potential performance risks
- Suggest improvement opportunities

Outputs:

- Locality recommendations
- Conflict-miss recommendations
- Working-set recommendations
- Hotspot optimization guidance