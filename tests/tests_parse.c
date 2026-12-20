#include <stdio.h>
#include "devices.h"
#include <string.h>
#include "unity.h"

extern DeviceContainer *container;

void test_parsing_correct_json()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":35.5,\"humidity\":50,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NOT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 1);

	TEST_ASSERT_EQUAL_STRING("sensor_1", device->device_id);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 35.5f, device->temperature);
	TEST_ASSERT_EQUAL_INT(50, device->humidity);
	TEST_ASSERT_EQUAL_INT(85, device->battery);
	TEST_ASSERT_EQUAL_INT64(1794301200, device->timestamp);
}

void test_parsing_empty_json()
{
	char *payload = "{}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_parsing_missing_data()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"humidity\":50,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_parsing_invalid_data_type()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":\"abc\",\"humidity\":50,\"battery\":85,\"timestamp\":1794301200}";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_parsing_invalid_json_syntax()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":\"abc\",\"humidity\":50,\"battery\":85,\"timestamp\":1794301200";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_1");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_parsing_empty_device_id()
{
	char *payload = "{\"device_id\":\"\",\"temperature\":\"abc\",\"humidity\":50,\"battery\":85,\"timestamp\":1794301200";

	Device *device = devices_update(container, payload, strlen(payload), "");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}

void test_parsing_id_not_match_topic_id()
{
	char *payload = "{\"device_id\":\"sensor_1\",\"temperature\":\"abc\",\"humidity\":50,\"battery\":85,\"timestamp\":1794301200";

	Device *device = devices_update(container, payload, strlen(payload), "sensor_2");

	TEST_ASSERT_NULL(device);
	TEST_ASSERT_EQUAL_INT(container->count, 0);
}