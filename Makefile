all: chip8
	gcc src/main.c build/chip8.o -lraylib -o chip8

chip8: src/chip8.c
	@mkdir -p build
	gcc -c src/chip8.c -o build/chip8.o

run:
	./chip8

clean:
	rm chip8
