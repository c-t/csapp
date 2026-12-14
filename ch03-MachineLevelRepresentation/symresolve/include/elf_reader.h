#ifndef ELF_READER_H
#define ELF_READER_H

#include <elf.h>

int validate_elf(Elf64_Ehdr *ehdr);

#endif