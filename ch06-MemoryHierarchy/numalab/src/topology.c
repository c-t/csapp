#define _POSIX_C_SOURCE 200809L

#include "../include/numalab.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned int *values;
    size_t count;
    size_t capacity;
} id_list_t;

static void set_error(numalab_error_t *error, int error_code)
{
    if (error != NULL) {
        error->error_code = error_code;
    }
}

static numalab_status_t fail(numalab_status_t status, numalab_error_t *error,
                             int error_code)
{
    set_error(error, error_code);
    return status;
}

static int compare_unsigned(const void *left, const void *right)
{
    const unsigned int left_value = *(const unsigned int *)left;
    const unsigned int right_value = *(const unsigned int *)right;

    return left_value < right_value ? -1 : left_value > right_value ? 1 : 0;
}

static void id_list_destroy(id_list_t *list)
{
    free(list->values);
    list->values = NULL;
    list->count = 0;
    list->capacity = 0;
}

static numalab_status_t append_id(id_list_t *list, unsigned int value,
                                  numalab_error_t *error)
{
    unsigned int *values;
    size_t capacity;

    if (list->count == list->capacity) {
        if (list->capacity == 0) {
            capacity = 8;
        } else {
            if (list->capacity > SIZE_MAX / 2) {
                return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
            }
            capacity = list->capacity * 2;
        }
        if (capacity > SIZE_MAX / sizeof(*values)) {
            return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
        }
        values = realloc(list->values, capacity * sizeof(*values));
        if (values == NULL) {
            return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, errno);
        }
        list->values = values;
        list->capacity = capacity;
    }

    list->values[list->count++] = value;
    return NUMALAB_STATUS_OK;
}

static numalab_status_t parse_id_list(const char *text, bool allow_empty,
                                      id_list_t *list,
                                      numalab_error_t *error)
{
    const char *cursor = text;
    numalab_status_t status;

    list->values = NULL;
    list->count = 0;
    list->capacity = 0;
    if (text == NULL) {
        return fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
    }

    while (isspace((unsigned char)*cursor)) {
        ++cursor;
    }
    if (*cursor == '\0') {
        return allow_empty ? NUMALAB_STATUS_OK
                           : fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
    }

    while (*cursor != '\0') {
        unsigned long first;
        unsigned long last;
        char *end;

        if (!isdigit((unsigned char)*cursor)) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto parse_error;
        }
        errno = 0;
        first = strtoul(cursor, &end, 10);
        if (errno == ERANGE || end == cursor || first > UINT_MAX) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, ERANGE);
            goto parse_error;
        }
        cursor = end;
        last = first;
        if (*cursor == '-') {
            ++cursor;
            if (!isdigit((unsigned char)*cursor)) {
                status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
                goto parse_error;
            }
            errno = 0;
            last = strtoul(cursor, &end, 10);
            if (errno == ERANGE || end == cursor || last > UINT_MAX ||
                last < first) {
                status = fail(NUMALAB_STATUS_PARSE_ERROR, error, ERANGE);
                goto parse_error;
            }
            cursor = end;
        }

        for (unsigned long value = first;; ++value) {
            status = append_id(list, (unsigned int)value, error);
            if (status != NUMALAB_STATUS_OK) {
                goto parse_error;
            }
            if (value == last) {
                break;
            }
        }

        while (isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (*cursor == '\0') {
            break;
        }
        if (*cursor != ',') {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto parse_error;
        }
        ++cursor;
        while (isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (*cursor == '\0') {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto parse_error;
        }
    }

    qsort(list->values, list->count, sizeof(*list->values), compare_unsigned);
    for (size_t index = 1; index < list->count; ++index) {
        if (list->values[index] == list->values[index - 1]) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto parse_error;
        }
    }
    return NUMALAB_STATUS_OK;

parse_error:
    id_list_destroy(list);
    return status;
}

static bool id_list_contains(const id_list_t *list, unsigned int value)
{
    return list->count != 0 &&
           bsearch(&value, list->values, list->count, sizeof(*list->values),
                   compare_unsigned) != NULL;
}

static numalab_status_t read_text_line(const char *path, char **text,
                                       numalab_error_t *error)
{
    FILE *stream;
    size_t capacity = 0;
    ssize_t length;

    stream = fopen(path, "r");
    if (stream == NULL) {
        if (errno == ENOENT) {
            return fail(NUMALAB_STATUS_NOT_SUPPORTED, error, errno);
        }
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }

    *text = NULL;
    errno = 0;
    length = getline(text, &capacity, stream);
    if (length < 0) {
        bool read_error = ferror(stream) != 0;
        int error_code = read_error ? (errno != 0 ? errno : EIO) : EINVAL;

        free(*text);
        *text = NULL;
        (void)fclose(stream);
        return fail(read_error ? NUMALAB_STATUS_SYSTEM_ERROR
                               : NUMALAB_STATUS_PARSE_ERROR,
                    error, error_code);
    }
    if (fclose(stream) != 0) {
        free(*text);
        *text = NULL;
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }

    return NUMALAB_STATUS_OK;
}

static numalab_status_t make_path(char *path, size_t capacity,
                                  const char *directory,
                                  unsigned int node_id, const char *file,
                                  numalab_error_t *error)
{
    int length = snprintf(path, capacity, "%s/node%u/%s", directory, node_id,
                          file);

    if (length < 0 || (size_t)length >= capacity) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, ENAMETOOLONG);
    }
    return NUMALAB_STATUS_OK;
}

static numalab_status_t read_allowed_ids(const char *path, id_list_t *cpus,
                                         id_list_t *memory_nodes,
                                         numalab_error_t *error)
{
    const char cpu_label[] = "Cpus_allowed_list:";
    const char memory_label[] = "Mems_allowed_list:";
    char *line = NULL;
    size_t capacity = 0;
    bool found_cpus = false;
    bool found_memory = false;
    FILE *stream = fopen(path, "r");
    numalab_status_t status = NUMALAB_STATUS_OK;

    cpus->values = NULL;
    cpus->count = 0;
    cpus->capacity = 0;
    memory_nodes->values = NULL;
    memory_nodes->count = 0;
    memory_nodes->capacity = 0;
    if (stream == NULL) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }

    errno = 0;
    while (getline(&line, &capacity, stream) >= 0) {
        if (!found_cpus && strncmp(line, cpu_label, sizeof(cpu_label) - 1) == 0) {
            status = parse_id_list(line + sizeof(cpu_label) - 1, false, cpus,
                                   error);
            if (status != NUMALAB_STATUS_OK) {
                goto cleanup;
            }
            found_cpus = true;
        } else if (!found_memory &&
                   strncmp(line, memory_label, sizeof(memory_label) - 1) == 0) {
            status = parse_id_list(line + sizeof(memory_label) - 1, false,
                                   memory_nodes, error);
            if (status != NUMALAB_STATUS_OK) {
                goto cleanup;
            }
            found_memory = true;
        }
        if (found_cpus && found_memory) {
            break;
        }
    }
    if (ferror(stream)) {
        status = fail(NUMALAB_STATUS_SYSTEM_ERROR, error,
                      errno != 0 ? errno : EIO);
    } else if (!found_cpus || !found_memory) {
        status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
    }

cleanup:
    free(line);
    if (fclose(stream) != 0 && status == NUMALAB_STATUS_OK) {
        status = fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }
    if (status != NUMALAB_STATUS_OK) {
        id_list_destroy(cpus);
        id_list_destroy(memory_nodes);
    }
    return status;
}

static numalab_status_t read_memory_total(const char *path,
                                         unsigned int expected_node,
                                         uint64_t *memory_total_bytes,
                                         numalab_error_t *error)
{
    char *line = NULL;
    size_t capacity = 0;
    FILE *stream = fopen(path, "r");
    numalab_status_t status = NUMALAB_STATUS_OK;
    bool found = false;

    if (stream == NULL) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }

    errno = 0;
    while (getline(&line, &capacity, stream) >= 0) {
        char *field = strstr(line, "MemTotal:");
        char *cursor;
        char *end;
        unsigned int line_node;
        unsigned long long kibibytes;

        if (field == NULL) {
            continue;
        }
        if (sscanf(line, "Node %u MemTotal:", &line_node) != 1 ||
            line_node != expected_node) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto cleanup;
        }
        cursor = field + strlen("MemTotal:");
        while (isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (!isdigit((unsigned char)*cursor)) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto cleanup;
        }
        errno = 0;
        kibibytes = strtoull(cursor, &end, 10);
        if (errno == ERANGE || end == cursor ||
            kibibytes > UINT64_MAX / UINT64_C(1024)) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, ERANGE);
            goto cleanup;
        }
        cursor = end;
        while (isspace((unsigned char)*cursor)) {
            ++cursor;
        }
        if (strncmp(cursor, "kB", 2) != 0 ||
            (cursor[2] != '\0' &&
             !isspace((unsigned char)cursor[2]))) {
            status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
            goto cleanup;
        }

        *memory_total_bytes =
            (uint64_t)kibibytes * UINT64_C(1024);
        found = true;
        break;
    }
    if (status == NUMALAB_STATUS_OK && ferror(stream)) {
        status = fail(NUMALAB_STATUS_SYSTEM_ERROR, error,
                      errno != 0 ? errno : EIO);
    } else if (status == NUMALAB_STATUS_OK && !found) {
        status = fail(NUMALAB_STATUS_PARSE_ERROR, error, EINVAL);
    }

cleanup:
    free(line);
    if (fclose(stream) != 0 && status == NUMALAB_STATUS_OK) {
        status = fail(NUMALAB_STATUS_SYSTEM_ERROR, error, errno);
    }
    return status;
}

static numalab_status_t intersect_cpu_ids(const id_list_t *node_cpus,
                                          const id_list_t *allowed_cpus,
                                          unsigned int **intersection,
                                          size_t *intersection_count,
                                          numalab_error_t *error)
{
    size_t node_index = 0;
    size_t allowed_index = 0;
    size_t count = 0;
    unsigned int *values;

    while (node_index < node_cpus->count &&
           allowed_index < allowed_cpus->count) {
        if (node_cpus->values[node_index] == allowed_cpus->values[allowed_index]) {
            ++count;
            ++node_index;
            ++allowed_index;
        } else if (node_cpus->values[node_index] <
                   allowed_cpus->values[allowed_index]) {
            ++node_index;
        } else {
            ++allowed_index;
        }
    }

    *intersection = NULL;
    *intersection_count = count;
    if (count == 0) {
        return NUMALAB_STATUS_OK;
    }
    if (count > SIZE_MAX / sizeof(*values)) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
    }
    values = malloc(count * sizeof(*values));
    if (values == NULL) {
        return fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, errno);
    }

    node_index = 0;
    allowed_index = 0;
    count = 0;
    while (node_index < node_cpus->count &&
           allowed_index < allowed_cpus->count) {
        if (node_cpus->values[node_index] == allowed_cpus->values[allowed_index]) {
            values[count++] = node_cpus->values[node_index];
            ++node_index;
            ++allowed_index;
        } else if (node_cpus->values[node_index] <
                   allowed_cpus->values[allowed_index]) {
            ++node_index;
        } else {
            ++allowed_index;
        }
    }

    *intersection = values;
    return NUMALAB_STATUS_OK;
}

void numalab_topology_destroy(numalab_topology_t *topology)
{
    size_t index;

    if (topology == NULL) {
        return;
    }
    if (topology->nodes != NULL) {
        for (index = 0; index < topology->node_count; ++index) {
            free(topology->nodes[index].cpu_ids);
            free(topology->nodes[index].allowed_cpu_ids);
        }
    }
    free(topology->nodes);
    topology->nodes = NULL;
    topology->node_count = 0;
}

numalab_status_t numalab_topology_discover(
    const char *sysfs_node_directory, const char *proc_status_path,
    numalab_topology_t *topology, numalab_error_t *error)
{
    char online_path[PATH_MAX];
    char *online_text = NULL;
    id_list_t node_ids = {0};
    id_list_t allowed_cpus = {0};
    id_list_t allowed_memory_nodes = {0};
    numalab_topology_t discovered = {0};
    numalab_status_t status;
    size_t index;
    int path_length;

    set_error(error, 0);
    if (sysfs_node_directory == NULL || proc_status_path == NULL ||
        topology == NULL) {
        return NUMALAB_STATUS_INVALID_ARGUMENT;
    }
    if (topology->nodes != NULL || topology->node_count != 0) {
        return NUMALAB_STATUS_INVALID_ARGUMENT;
    }
    path_length = snprintf(online_path, sizeof(online_path), "%s/online",
                           sysfs_node_directory);
    if (path_length < 0 || (size_t)path_length >= sizeof(online_path)) {
        return fail(NUMALAB_STATUS_SYSTEM_ERROR, error, ENAMETOOLONG);
    }

    status = read_text_line(online_path, &online_text, error);
    if (status != NUMALAB_STATUS_OK) {
        goto cleanup;
    }
    status = parse_id_list(online_text, false, &node_ids, error);
    free(online_text);
    online_text = NULL;
    if (status != NUMALAB_STATUS_OK) {
        goto cleanup;
    }
    if (node_ids.count == 0) {
        status = fail(NUMALAB_STATUS_NOT_SUPPORTED, error, ENODEV);
        goto cleanup;
    }

    status = read_allowed_ids(proc_status_path, &allowed_cpus,
                              &allowed_memory_nodes, error);
    if (status != NUMALAB_STATUS_OK) {
        goto cleanup;
    }
    if (node_ids.count > SIZE_MAX / sizeof(*discovered.nodes)) {
        status = fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, EOVERFLOW);
        goto cleanup;
    }
    discovered.nodes = calloc(node_ids.count, sizeof(*discovered.nodes));
    if (discovered.nodes == NULL) {
        status = fail(NUMALAB_STATUS_OUT_OF_MEMORY, error, errno);
        goto cleanup;
    }
    discovered.node_count = node_ids.count;

    for (index = 0; index < node_ids.count; ++index) {
        char path[PATH_MAX];
        char *cpu_text = NULL;
        id_list_t node_cpus = {0};
        numalab_node_t *node = &discovered.nodes[index];

        node->node_id = node_ids.values[index];
        status = make_path(path, sizeof(path), sysfs_node_directory,
                           node->node_id, "cpulist", error);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        status = read_text_line(path, &cpu_text, error);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        status = parse_id_list(cpu_text, true, &node_cpus, error);
        free(cpu_text);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        node->cpu_ids = node_cpus.values;
        node->cpu_count = node_cpus.count;
        node_cpus.values = NULL;
        node_cpus.count = 0;

        id_list_t node_cpu_view = {
            .values = node->cpu_ids,
            .count = node->cpu_count,
            .capacity = node->cpu_count};
        status = intersect_cpu_ids(&node_cpu_view, &allowed_cpus,
                                   &node->allowed_cpu_ids,
                                   &node->allowed_cpu_count, error);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        node->memory_allowed =
            id_list_contains(&allowed_memory_nodes, node->node_id);

        status = make_path(path, sizeof(path), sysfs_node_directory,
                           node->node_id, "meminfo", error);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        status = read_memory_total(path, node->node_id,
                                   &node->memory_total_bytes, error);
        if (status != NUMALAB_STATUS_OK) {
            goto cleanup;
        }
        node->has_memory_total = true;
    }

    *topology = discovered;
    discovered.nodes = NULL;
    discovered.node_count = 0;
    status = NUMALAB_STATUS_OK;

cleanup:
    free(online_text);
    id_list_destroy(&node_ids);
    id_list_destroy(&allowed_cpus);
    id_list_destroy(&allowed_memory_nodes);
    numalab_topology_destroy(&discovered);
    return status;
}

bool numalab_topology_supports_remote_memory(
    const numalab_topology_t *topology)
{
    size_t source_index;
    size_t target_index;

    if (topology == NULL || topology->nodes == NULL) {
        return false;
    }
    for (source_index = 0; source_index < topology->node_count;
         ++source_index) {
        const numalab_node_t *source = &topology->nodes[source_index];

        if (source->allowed_cpu_count == 0 || !source->memory_allowed ||
            !source->has_memory_total || source->memory_total_bytes == 0) {
            continue;
        }
        for (target_index = 0; target_index < topology->node_count;
             ++target_index) {
            const numalab_node_t *target = &topology->nodes[target_index];

            if (target_index != source_index && target->memory_allowed &&
                target->has_memory_total && target->memory_total_bytes != 0) {
                return true;
            }
        }
    }
    return false;
}
