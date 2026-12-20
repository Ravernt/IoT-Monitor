#include <stdio.h>
#include <stdlib.h>
#include <cjson/cJSON.h>
#include <mosquitto.h>
#include <time.h>
#include "devices.h"
#include <string.h>
#include "output.h"
#include "config.h"
#include "alert.h"

typedef enum
{
	ALARM_HIGH_TEMPERATURE,
	ALARM_HIGH_HUMIDITY,
	ALARM_LOW_BATTERY,
	ALARM_COUNT
} alarm_type_t;

static const char *alarm_names[] = {
	"HIGH_TEMPERATURE",
	"HIGH_HUMIDITY",
	"LOW_BATTERY"};

static const char *alarm_descriptions[] = {
	"[WARNING] Device %s temperature is too high (%.2lf C)\n",
	"[WARNING] Device %s humidity is too high (%.2lf %%)\n",
	"[WARNING] Device %s battery is low (%.0lf %%)\n"};

void alert_print_warning(FILE *output, int alarm, char *device_id, double value)
{
	if (alarm < 0 || alarm >= ALARM_COUNT)
		return;

	output_printf(output, alarm_descriptions[alarm], device_id, value);
}

void alert_publish(struct mosquitto *mosq, int alarm, char *device_id, double value, time_t timestamp)
{
	if (alarm < 0 || alarm >= ALARM_COUNT)
		return;

	cJSON *msg = cJSON_CreateObject();

	if (msg == NULL)
		return;

	cJSON *j_id = cJSON_CreateString(device_id);
	if (j_id == NULL)
	{
		cJSON_Delete(msg);
		return;
	}

	cJSON_AddItemToObject(msg, "device_id", j_id);

	cJSON *j_alarm = cJSON_CreateString(alarm_names[alarm]);

	if (j_alarm == NULL)
	{
		cJSON_Delete(msg);
		return;
	}

	cJSON_AddItemToObject(msg, "alert", j_alarm);

	cJSON *j_value = cJSON_CreateNumber(value);
	if (j_value == NULL)
	{
		cJSON_Delete(msg);
		return;
	}

	cJSON_AddItemToObject(msg, "value", j_value);

	cJSON *j_time = cJSON_CreateNumber(timestamp);
	if (j_time == NULL)
	{
		cJSON_Delete(msg);
		return;
	}

	cJSON_AddItemToObject(msg, "timestamp", j_time);

	char *string = cJSON_Print(msg);
	if (string == NULL)
	{
		fprintf(stderr, "Failed to print monitor.\n");
		cJSON_Delete(msg);
		return;
	}

	char topic[256];
	snprintf(topic, sizeof(topic), "iot/devices/%s/alert", device_id);

	int rc = mosquitto_publish(mosq, NULL, topic, strlen(string), string, 0, false);

	if (rc != MOSQ_ERR_SUCCESS)
		fprintf(stderr, "Failed to publish alert: %s\n", mosquitto_strerror(rc));

	cJSON_Delete(msg);
	free(string);
}

void alert_detect_warnings(struct mosquitto *mosq, Config *config, FILE *output, Device *device)
{
	if (config == NULL || device == NULL || mosq == NULL)
		return;

	int warnings_detected = 0;

	if (device->temperature > config->high_temperature_threshold)
	{
		alert_print_warning(output, ALARM_HIGH_TEMPERATURE, device->device_id, device->temperature);
		alert_publish(mosq, ALARM_HIGH_TEMPERATURE, device->device_id, device->temperature, device->timestamp);
		warnings_detected++;
	}

	if (device->humidity > config->high_humidity_threshold)
	{
		alert_print_warning(output, ALARM_HIGH_HUMIDITY, device->device_id, device->humidity);
		alert_publish(mosq, ALARM_HIGH_HUMIDITY, device->device_id, device->humidity, device->timestamp);
		warnings_detected++;
	}

	if (device->battery < config->low_battery_threshold)
	{
		alert_print_warning(output, ALARM_LOW_BATTERY, device->device_id, device->battery);
		alert_publish(mosq, ALARM_LOW_BATTERY, device->device_id, device->battery, device->timestamp);
		warnings_detected++;
	}

	if (warnings_detected > 0)
		output_printf(output, "\n");
}