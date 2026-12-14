#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <elf.h>

#include "common.h"
#include "symbols.h"
#include "elf_reader.h"
#include "demangle.h"

static Symbol *g_symbols = NULL;
static size_t  g_count   = 0;

static const char *symbol_type_string(uint8_t type)
{
    switch (type)
    {
        case STT_FUNC:
            return "FUNC";

        case STT_OBJECT:
            return "OBJECT";

        default:
            return "OTHER";
    }
}

static int compare_symbols(const void *a, const void *b)
{
    const Symbol *sa = a;
    const Symbol *sb = b;

    if (sa->address < sb->address)
        return -1;

    if (sa->address > sb->address)
        return 1;

    return 0;
}

int load_symbols(const char *path)
{
    FILE *fp = fopen(path, "rb");

    if (!fp)
    {
        perror("fopen");
        return -1;
    }

    Elf64_Ehdr ehdr;

    fread(&ehdr, sizeof(ehdr), 1, fp);

    if (validate_elf(&ehdr) != 0)
    {
        fprintf(stderr, "Not a valid ELF file\n");
        fclose(fp);
        return -1;
    }

    Elf64_Shdr *sections = malloc(ehdr.e_shentsize * ehdr.e_shnum);

    fseek(fp, ehdr.e_shoff, SEEK_SET);
    fread(sections, ehdr.e_shentsize, ehdr.e_shnum, fp);

    Elf64_Shdr shstr_hdr = sections[ehdr.e_shstrndx];

    char *section_names = malloc(shstr_hdr.sh_size);

    fseek(fp, shstr_hdr.sh_offset, SEEK_SET);

    fread(section_names, 1, shstr_hdr.sh_size, fp);

    Elf64_Shdr *symtab = NULL;
    Elf64_Shdr *strtab = NULL;

    for (int i = 0; i < ehdr.e_shnum; i++)
    {
        const char *name = section_names + sections[i].sh_name;

        if (strcmp(name, ".symtab") == 0)
            symtab = &sections[i];

        if (strcmp(name, ".strtab") == 0)
            strtab = &sections[i];
    }

    if (!symtab || !strtab)
    {
        fprintf(stderr, "Missing symbol table\n");

        free(section_names);
        free(sections);
        fclose(fp);

        return -1;
    }

    char *string_table = malloc(strtab->sh_size);

    fseek(fp, strtab->sh_offset, SEEK_SET);
    fread(string_table, 1, strtab->sh_size, fp);

    size_t symbol_count = symtab->sh_size / sizeof(Elf64_Sym);

    Elf64_Sym *symbols = malloc(symtab->sh_size);

    fseek(fp, symtab->sh_offset, SEEK_SET);
    fread(symbols, sizeof(Elf64_Sym), symbol_count, fp);

    g_symbols = calloc(symbol_count, sizeof(Symbol));

    for (size_t i = 0; i < symbol_count; i++)
    {
        Elf64_Sym *sym = &symbols[i];

        uint8_t type = ELF64_ST_TYPE(sym->st_info);

        if (type != STT_FUNC)
            continue;

        const char *symbol_name = string_table + sym->st_name;
		const char *display_name = demangle_symbol(symbol_name);
		strncpy(g_symbols[g_count].name, display_name, MAX_SYMBOL_NAME - 1);

		g_symbols[g_count].name[MAX_SYMBOL_NAME - 1] = '\0';

        g_symbols[g_count].address = sym->st_value;
        g_symbols[g_count].size = sym->st_size;
        g_symbols[g_count].type = type;

        g_count++;
    }

	qsort(g_symbols, g_count, sizeof(Symbol), compare_symbols);

    free(symbols);
    free(string_table);
    free(section_names);
    free(sections);

    fclose(fp);

    return 0;
}

void print_symbols(void)
{
    printf("%-18s %-10s %-10s %s\n", "Address", "Size", "Type", "Name");
    printf("-------------------------------------------------------------\n");

    for (size_t i = 0; i < g_count; i++)
    {
        printf("0x%016lx %-10lu %-10s %s\n", g_symbols[i].address, g_symbols[i].size, symbol_type_string(g_symbols[i].type),g_symbols[i].name);
    }
}

void free_symbols(void)
{
    free(g_symbols);
    g_symbols = NULL;
    g_count = 0;
}

const Symbol *resolve_address(uint64_t address)
{
    int left = 0;
    int right = (int)g_count - 1;

    while (left <= right)
    {
        int mid = left + (right - left) / 2;

        const Symbol *sym = &g_symbols[mid];

        uint64_t start = sym->address;
        uint64_t end = start + sym->size;

        if (address < start)
        {
            right = mid - 1;
        }
        else if (address >= end)
        {
            left = mid + 1;
        }
        else
        {
            return sym;
        }
    }

    return NULL;
}

size_t symbol_count(void)
{
    return g_count;
}