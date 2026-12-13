CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic
TARGET  = build/restaurant

all: $(TARGET)

$(TARGET): src/restaurant.c
	mkdir -p build
	$(CC) $(CFLAGS) src/restaurant.c -o $(TARGET)

run: all
	./$(TARGET)

test: all
	sh tests/run_tests.sh

clean:
	rm -rf build ingredients.txt
