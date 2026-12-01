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

### Miss Classifier

Responsible for:

- Compulsory miss detection
- Conflict miss detection
- Capacity miss detection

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