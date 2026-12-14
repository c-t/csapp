#ifndef SYMBOLS_H
#define SYMBOLS_H

#include <stdint.h>
#include <stddef.h>

#include "common.h"

typedef struct
{
    char     name[MAX_SYMBOL_NAME];
    uint64_t address;
    uint64_t size;
    uint8_t  type;
} Symbol;

int load_symbols(const char *path);
void print_symbols(void);
void free_symbols(void);
const Symbol *resolve_address(uint64_t address);
size_t symbol_count(void);

#endif