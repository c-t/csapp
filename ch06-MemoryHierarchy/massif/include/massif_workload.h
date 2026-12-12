#ifndef MASSIF_WORKLOAD_H
#define MASSIF_WORKLOAD_H

#include "massif.h"

/* Requires an initialized tracker with no active allocations or snapshots. */
massif_status_t massif_run_demo_profile(massif_tracker_t *tracker);

#endif
