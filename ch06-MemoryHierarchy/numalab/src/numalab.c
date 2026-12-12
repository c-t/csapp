#include "../include/numalab.h"

const char *numalab_status_string(numalab_status_t status)
{
    switch (status) {
    case NUMALAB_STATUS_OK:
        return "success";
    case NUMALAB_STATUS_INVALID_ARGUMENT:
        return "invalid argument";
    case NUMALAB_STATUS_NOT_SUPPORTED:
        return "NUMA operation is not supported";
    case NUMALAB_STATUS_SYSTEM_ERROR:
        return "system interface error";
    case NUMALAB_STATUS_OUT_OF_MEMORY:
        return "out of memory";
    case NUMALAB_STATUS_PARSE_ERROR:
        return "malformed NUMA topology data";
    case NUMALAB_STATUS_PLACEMENT_MISMATCH:
        return "page placement does not match the requested NUMA node";
    }

    return "unknown status";
}
