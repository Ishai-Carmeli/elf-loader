all: loader

loader: loader.o startup.o start.o
	ld -o loader loader.o startup.o start.o -L/usr/lib32 -lc -T auxiliary-files/linking_script -dynamic-linker /lib32/ld-linux.so.2

loader.o: loader.c
	gcc -m32 -c loader.c -o loader.o

start.o: auxiliary-files/start.s
	nasm -f elf32 auxiliary-files/start.s -o start.o

startup.o: auxiliary-files/startup.s
	nasm -f elf32 auxiliary-files/startup.s -o startup.o

clean:
	rm -f loader loader.o startup.o start.o

.PHONY: all clean