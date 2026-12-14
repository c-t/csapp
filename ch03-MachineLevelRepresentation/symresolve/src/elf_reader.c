#include "elf_reader.h"

int validate_elf(Elf64_Ehdr *ehdr)
{
    if (!ehdr)
        return -1;

    if (ehdr->e_ident[EI_MAG0] != ELFMAG0)
        return -1;

    if (ehdr->e_ident[EI_MAG1] != ELFMAG1)
        return -1;

    if (ehdr->e_ident[EI_MAG2] != ELFMAG2)
        return -1;

    if (ehdr->e_ident[EI_MAG3] != ELFMAG3)
        return -1;

    return 0;
}