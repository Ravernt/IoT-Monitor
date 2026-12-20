#include <stdio.h>
#include "devices.h"
#include <string.h>
#include "unity.h"

extern DeviceContainer *container;

void test_telemetry_too_high_temperature()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":99999,\"humidity\":50,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_too_low_temperature()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":-99999,\"humidity\":50,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_negative_humidity()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":-10,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_above_100_humidity()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":150,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_negative_battery()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":50,\"battery\":-5,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_above_100_battery()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":50,\"battery\":105,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_telemetry_negative_timestamp()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":50,\"battery\":85,\"timestamp\":-1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}