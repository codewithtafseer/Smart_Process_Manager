CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
TARGET = spm

.PHONY: all clean run

all: $(TARGET)

$(TARGET): src/main.c
	$(CC) $(CFLAGS) -o $(TARGET) src/main.c

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
