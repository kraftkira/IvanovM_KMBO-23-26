cc = gcc -Wall -Wextra

all: cmdcalc

main.o: main.c calc.h
	$(cc) -c main.c -o main.o

calc.o: calc.c calc.h
	$(cc) -c calc.c -o calc.o

cmdcalc: main.o calc.o
	$(cc) main.o calc.o -o cmdcalc

run: cmdcalc clean
	./cmdcalc 41 + 33 111 - 8 -k 2

primer: prakt1_prog_test.sh cmdcalc clean
	bash ./prakt1_prog_test.sh ./cmdcalc
	
clean:
	rm -f main.o calc.o cmdcalc

.PHONY: all run clean primer
