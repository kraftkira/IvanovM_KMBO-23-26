CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(TARGET)

main.o: main.c operations.h
	$(CC) $(CFLAGS) -c main.c -o main.o

operations.o: operations.c operations.h
	$(CC) $(CFLAGS) -c operations.c -o operations.o

.PHONY: all clean test

clean:
	rm -f $(OBJECTS) $(TARGET)

test: all
	bash ./test.sh
