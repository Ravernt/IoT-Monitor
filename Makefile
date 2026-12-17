
CC = gcc

CFLAGS = -Wall -Wextra -g -I./src -I./include
LDFLAGS =
LDLIBS = -lmosquitto -lcjson

TARGET = builds/iot_monitor
SOURCES = src/iot_monitor.c src/devices.c src/alarm.c src/output.c src/config.c

all: $(TARGET)

$(TARGET): $(SOURCES)
	mkdir -p builds
	$(CC) $(CFLAGS) $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean