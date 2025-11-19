CC = clang
CFLAGS = -std=c99 -Wall -pedantic -Werror
TARGET = pa1
SOURCES = main.c ipc.c process.c utils.c
HEADERS = ipc.h pa1.h common.h ipc_impl.h process.h utils.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET) events.log pipes.log

run: $(TARGET)
	./$(TARGET) -p 2

.PHONY: all clean run
