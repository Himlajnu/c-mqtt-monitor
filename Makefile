CC = gcc
CFLAGS = -std=c17 -Wall -Wextra -Werror -pedantic -pthread
LDLIBS = -lmosquitto -lcjson -lm

TARGET = iot_monitor
SOURCES = $(wildcard *.c)
HEADERS = $(wildcard *.h)

.PHONY: all clean

ALL: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

clean:
	rm -f $(TARGET)