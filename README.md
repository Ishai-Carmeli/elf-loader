# ELF Loader

A small program loader in C. It loads a 32-bit static Linux program into memory and runs it, a job normally done by the operating system.

I built it for the Systems Programming Lab course at Ben-Gurion University, to learn how a program gets from a file on disk into memory.

## How it works

1. Maps the ELF file into memory and reads its program headers.
2. Maps each `LOAD` segment to the address it asks for, using `mmap` with the segment's read, write and execute permissions.
3. Jumps to the program's entry point and passes it the command-line arguments.

It also prints the details of each segment it loads, similar to `readelf -l`.

The loader and the loaded program share the same memory space. To keep them from overlapping, a linker script places the loader at a lower address than usual.

## What was given

The course provided three files:

- `startup.s`: sets up the arguments and jumps to the loaded program.
- `start.s`: the loader's own starting point and system call code.
- `linking_script`: places the loader at a lower address.

I wrote `loader.c` and the makefile.

## Build and run

You need Linux, make, NASM and GCC with 32-bit support (`gcc-multilib` on Ubuntu).

The three course files are not included in this repository. The makefile expects them in a folder named `auxiliary-files`.

```bash
make
./loader <program> [arguments]
```

## Limitations

- It runs only static 32-bit programs that don't use shared libraries.
- It doesn't clear the memory for uninitialized global variables (`.bss`), so programs that rely on it being zero may not work correctly.
