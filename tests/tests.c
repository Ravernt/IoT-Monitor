#include <stdio.h>
#include "devices.h"
#include <string.h>
#include "unity.h"

DeviceContainer *container = NULL;

void setUp(void)
{
	container = devices_create_container(1);
}

void tearDown(void)
{
	devices_destroy_container(container);
	container = NULL;
}

void test_parsing_correct_json();
void test_parsing_empty_json();
void test_parsing_missing_data();
void test_parsing_invalid_data_type();
void test_parsing_invalid_json_syntax();
void test_parsing_empty_device_id();
void test_parsing_id_not_match_topic_id();

void test_telemetry_too_high_temperature();
void test_telemetry_too_low_temperature();
void test_telemetry_negative_humidity();
void test_telemetry_above_100_humidity();
void test_telemetry_negative_battery();
void test_telemetry_above_100_battery();
void test_telemetry_negative_timestamp();

int main()
{
	UNITY_BEGIN();

	RUN_TEST(test_parsing_correct_json);
	RUN_TEST(test_parsing_empty_json);
	RUN_TEST(test_parsing_missing_data);
	RUN_TEST(test_parsing_invalid_data_type);
	RUN_TEST(test_parsing_invalid_json_syntax);
	RUN_TEST(test_parsing_empty_device_id);
	RUN_TEST(test_parsing_id_not_match_topic_id);

	RUN_TEST(test_telemetry_too_high_temperature);
	RUN_TEST(test_telemetry_too_low_temperature);
	RUN_TEST(test_telemetry_negative_humidity);
	RUN_TEST(test_telemetry_above_100_humidity);
	RUN_TEST(test_telemetry_negative_battery);
	RUN_TEST(test_telemetry_above_100_battery);
	RUN_TEST(test_telemetry_negative_timestamp);

	return UNITY_END();
}