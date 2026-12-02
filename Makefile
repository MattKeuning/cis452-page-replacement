CXX = g++
CXXFLAGS = -std=c++14 -Wall -Wextra -Wpedantic -O2

vmtrace: main.cpp policies.h
	$(CXX) $(CXXFLAGS) main.cpp -o vmtrace

short-loop: short-loop.asm
	nasm -f elf64 short-loop.asm -o short-loop.o
	ld short-loop.o -o short-loop

clean:
	rm -f vmtrace short-loop short-loop.o

.PHONY: clean
