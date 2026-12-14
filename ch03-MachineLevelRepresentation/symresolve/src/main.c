#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "symbols.h"
#include "source_info.h"

int main(int argc, char **argv)
{
    if (argc != 2 && argc != 3)
    {
        fprintf(stderr, "Usage:\n" "  %s <elf-file>\n" "  %s <elf-file> <address>\n", argv[0], argv[0]);
        return 1;
    }

    if (load_symbols(argv[1]) != 0)
        return 1;

    /*
     * Phase 1 mode
     */
    if (argc == 2)
    {
		printf("Symbols Loaded : %zu\n", symbol_count());
		printf("Lookup Method  : Binary Search\n\n");
        print_symbols();
        free_symbols();
        return 0;
    }

    /*
     * Phase 2 mode
     */
    uint64_t address = strtoull(argv[2], NULL, 0);
    const Symbol *sym = resolve_address(address);

    if (!sym)
    {
        printf("Address not found\n");
        return 1;
    }

    printf("%s+0x%lx\n", sym->name, address - sym->address);
	print_source_location(argv[1], address);
	
    free_symbols();

    return 0;
}
