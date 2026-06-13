#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <elf.h>

extern int startup(int argc, char **argv, void (*start)());

// Strings taken from the system's elf.h file at line 717 - 738
const char *phdr_type_name(Elf32_Word type) {
    switch (type) {
        case PT_NULL: return "NULL";
        case PT_LOAD: return "LOAD";
        case PT_DYNAMIC: return "DYNAMIC";
        case PT_INTERP: return "INTERP";
        case PT_NOTE: return "NOTE";
        case PT_SHLIB: return "SHLIB";
        case PT_PHDR: return "PHDR";
        case PT_TLS: return "TLS";
        case PT_NUM: return "NUM";
        case PT_LOOS: return "LOOS";
        case PT_GNU_EH_FRAME: return "GNU_EH_FRAME";
        case PT_GNU_STACK: return "GNU_STACK";
        case PT_GNU_RELRO: return "GNU_RELRO";
        case PT_GNU_PROPERTY: return "GNU_PROPERTY";
        case PT_GNU_SFRAME: return "GNU_SFRAME";
        case PT_SUNWBSS: return "SUNWBSS";
        case PT_SUNWSTACK: return "SUNWSTACK";
        case PT_HIOS: return "HIOS";
        case PT_LOPROC: return "LOPROC";
        case PT_HIPROC: return "HIPROC";
        default: return "UNKNOWN";
    }
}

int foreach_phdr(void *map_start, void (*func)(Elf32_Phdr *, int), int arg) {
    Elf32_Ehdr *ehdr = (Elf32_Ehdr *) map_start;
    Elf32_Phdr *phdr = (Elf32_Phdr *)((unsigned char *)map_start + ehdr->e_phoff);

    int i;
    for (i = 0; i < ehdr->e_phnum; i++) {
        func(phdr + i, arg);
    }

    return ehdr->e_phnum;
}

void print_phdr(Elf32_Phdr *phdr, int i) {
    printf("Program header number %d at address %p\n", i, (void *)phdr);
}

void print_phdr_info(Elf32_Phdr *phdr, int arg) {
    char flags[4];
    int n = 0;
    if (phdr->p_flags & PF_R) flags[n++] = 'R';
    if (phdr->p_flags & PF_W) flags[n++] = 'W';
    if (phdr->p_flags & PF_X) flags[n++] = 'E';
    flags[n] = '\0';

    printf("%s 0x%06x 0x%08x 0x%08x 0x%05x 0x%05x %s 0x%x\n",
           phdr_type_name(phdr->p_type),
           phdr->p_offset, phdr->p_vaddr, phdr->p_paddr,
           phdr->p_filesz, phdr->p_memsz, flags, phdr->p_align);
}

void print_loadable_phdr(Elf32_Phdr *phdr, int arg) {
    print_phdr_info(phdr, arg);
    if (phdr->p_type != PT_LOAD) return;

    int prot = 0;
    if (phdr->p_flags & PF_R) prot = prot | PROT_READ;
    if (phdr->p_flags & PF_W) prot = prot | PROT_WRITE;
    if (phdr->p_flags & PF_X) prot = prot | PROT_EXEC;

    int map = MAP_PRIVATE | MAP_FIXED;

    printf("  prot: 0x%x\n", prot);
    printf("  map: 0x%x\n", map);
}

void load_phdr(Elf32_Phdr *phdr, int fd) {
    if (phdr->p_type != PT_LOAD) return;

    print_loadable_phdr(phdr, fd);

    unsigned int vaddr = phdr->p_vaddr & 0xfffff000;
    unsigned int offset = phdr->p_offset & 0xfffff000;
    unsigned int padding = phdr->p_vaddr & 0xfff;

    int prot = 0;
    if (phdr->p_flags & PF_R) prot = prot | PROT_READ;
    if (phdr->p_flags & PF_W) prot = prot | PROT_WRITE;
    if (phdr->p_flags & PF_X) prot = prot | PROT_EXEC;

    void *map = mmap((void *)vaddr, phdr->p_memsz + padding,
                     prot, MAP_PRIVATE | MAP_FIXED, fd, offset);
    if (map == MAP_FAILED) { perror("mmap load_phdr"); exit(1); }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <elf-file>\n", argv[0]);
        return 1;
    }

    int fd = open(argv[1], O_RDONLY);
    if (fd < 0) { perror("open"); return 1; }

    int size = lseek(fd, 0, SEEK_END);
    lseek(fd, 0, SEEK_SET);

    void *map_start = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (map_start == MAP_FAILED) { perror("mmap"); close(fd); return 1; }

    printf("Type Offset VirtAddr PhysAddr FileSiz MemSiz Flg Align\n");
    foreach_phdr(map_start, load_phdr, fd);

    Elf32_Ehdr *ehdr = (Elf32_Ehdr *) map_start;
    startup(argc - 1, argv + 1, (void (*)()) ehdr->e_entry);

    munmap(map_start, size);
    close(fd);
    return 0;
}