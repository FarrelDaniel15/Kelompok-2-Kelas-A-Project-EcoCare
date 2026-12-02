CC      = gcc
CFLAGS  = -Wall -Wextra -g
SRC     = $(wildcard src/*.c)
HDR     = $(wildcard include/*.h)
TARGET  = farmcare

all: $(TARGET)

$(TARGET): $(SRC) $(HDR)
	$(CC) $(CFLAGS) -o $@ $(SRC)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	sh test/jalankan_tes.sh

clean:
	rm -f $(TARGET) $(TARGET).exe

.PHONY: all run test clean
