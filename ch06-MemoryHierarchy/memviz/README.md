# MemViz

MemViz is an educational analyzer for memory-address traces. It summarizes
page and cache-line access counts and derives locality, access-pattern, and
hot-region visualizations.

## Features

- Address-trace loading and address decomposition
- Page and cache-line histograms and heat maps
- Spatial and temporal locality analysis
- Sequential, strided, looping, and random-pattern classification
- A final summary of hot regions and cache-friendliness

All planned phases, through MemViz v1.0, are implemented.

## Progress

- [x] Phase 0 - Investigation
- [x] Phase 1 - Trace parser
- [x] Phase 2 - Address analysis
- [x] Phase 3 - Histograms
- [x] Phase 4 - Spatial locality
- [x] Phase 5 - Temporal locality
- [x] Phase 6 - Heat maps
- [x] Phase 7 - Pattern classification
- [x] Phase 8 - MemViz v1.0 summary

## Input format

Provide one address per line. Addresses may use the integer formats accepted
by C's base-detecting integer notation, including hexadecimal values such as
`0x1000`. The included sample trace is `samples/sample_trace.txt`.

MemViz analyzes the supplied addresses; it does not collect traces from a
running program or read hardware performance counters.

## Build, run, and test

Run these commands from this directory:

```bash
make
./build/memviz samples/sample_trace.txt
make test
```

The test suite has three assert-based executables covering trace parsing and
address analysis, locality behavior, and pattern classification. `make clean`
removes generated objects and binaries.

## Project notes

- [Design](docs/design.md)
- [Investigations](docs/investigations.md)
- [Implementation notes](docs/notes.md)
