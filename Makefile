all: chip8 main
	gcc build/main.o build/chip8.o -lraylib -o chip8

main: src/main.c
	@mkdir -p build
	gcc -c -g src/main.c -o build/main.o

chip8: src/chip8.c
	@mkdir -p build
	gcc -c -g src/chip8.c -o build/chip8.o

run:
	./chip8

clean:
	rm -rf chip8 build
