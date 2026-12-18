
CC = gcc

CFLAGS = -Wall -Wextra -g -I./src -I./include -I./tests
LDFLAGS =
LDLIBS = -lmosquitto -lcjson

UNITY_DIR = Unity/src
UNITY_SOURCE = $(UNITY_DIR)/unity.c

TARGET = builds/iot_monitor
SOURCES = src/iot_monitor.c src/devices.c src/alarm.c src/output.c src/config.c

TEST_TARGET = builds/iot_monitor_tests
TEST_SOURCES = tests/tests.c tests/tests_parse.c tests/tests_telemetry.c src/devices.c src/output.c

TEST_CFLAGS = $(CFLAGS) -I$(UNITY_DIR)

all: $(TARGET)

$(TARGET): $(SOURCES)
	mkdir -p builds
	$(CC) $(CFLAGS) $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $(TARGET)

tests: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SOURCES) $(UNITY_SOURCE)
	mkdir -p builds
	$(CC) $(TEST_CFLAGS) $(TEST_SOURCES) $(UNITY_SOURCE) $(LDFLAGS) $(LDLIBS) -o $(TEST_TARGET)

clean:
	rm -rf builds

.PHONY: all tests clean