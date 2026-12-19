#include <stdio.h>
#include <stdlib.h>
#include <cjson/cJSON.h>
#include <string.h>
#include <time.h>
#include "devices.h"
#include "output.h"

DeviceContainer *devices_create_container(int startCapacity)
{
	DeviceContainer *container = malloc(sizeof(DeviceContainer));

	if (container == NULL)
		return NULL;

	container->devices = malloc(startCapacity * sizeof(Device));

	if (container->devices == NULL)
	{
		free(container);
		return NULL;
	}

	container->capacity = startCapacity;
	container->count = 0;

	return container;
}

void devices_destroy_container(DeviceContainer *container)
{
	free(container->devices);
	free(container);
}

Device *devices_create(DeviceContainer *container, char *id)
{
	if (container->capacity <= container->count)
	{
		int new_capacity = container->capacity + 1;

		Device *temp = realloc(container->devices, new_capacity * sizeof(Device));

		if (temp == NULL)
			return NULL;

		container->devices = temp;
		container->capacity = new_capacity;
	}

	Device newDevice = {"", 0, 0, 0, 0};
	snprintf(newDevice.device_id, sizeof(newDevice.device_id), "%s", id);
	container->devices[container->count++] = newDevice;
	return &container->devices[container->count - 1];
}

Device *devices_find_or_create(DeviceContainer *container, char *id)
{
	for (size_t i = 0; i < container->count; i++)
	{
		if (strcmp(id, container->devices[i].device_id) == 0)
			return &container->devices[i];
	}

	return devices_create(container, id);
}

void devices_print(Device *device, FILE *output)
{
	time_t currentTime = (time_t)device->timestamp;
	struct tm *time = localtime(&currentTime);

	if (time == NULL)
		return;

	output_printf(output, "[%02d:%02d:%02d] Device: %s\n", time->tm_hour, time->tm_min, time->tm_sec, device->device_id);
	output_printf(output, "Temperature: %.1lf C\n", device->temperature);
	output_printf(output, "Humidity:    %.1lf %%\n", device->humidity);
	output_printf(output, "Battery:     %d %%\n", device->battery);
	output_printf(output, "\n");
}

Device *devices_update(DeviceContainer *container, char *data_ptr, int data_len)
{
	if (data_ptr == NULL || data_len <= 0)
		return NULL;

	char *data = malloc(data_len + 1);

	if (data == NULL)
		return NULL;

	memcpy(data, data_ptr, data_len);
	data[data_len] = '\0';

	cJSON *json = cJSON_Parse(data);

	free(data);

	if (json == NULL)
		return NULL;

	cJSON *jdevice_id = cJSON_GetObjectItemCaseSensitive(json, "device_id");
	cJSON *jtemperature = cJSON_GetObjectItemCaseSensitive(json, "temperature");
	cJSON *jhumidity = cJSON_GetObjectItemCaseSensitive(json, "humidity");
	cJSON *jbattery = cJSON_GetObjectItemCaseSensitive(json, "battery");
	cJSON *jtimestamp = cJSON_GetObjectItemCaseSensitive(json, "timestamp");

	if (!cJSON_IsString(jdevice_id) || !cJSON_IsNumber(jtemperature) || !cJSON_IsNumber(jhumidity) || !cJSON_IsNumber(jbattery) ||
		!cJSON_IsNumber(jtimestamp))
	{
		cJSON_Delete(json);
		return NULL;
	}

	char *device_id = jdevice_id->valuestring;
	double temperature = jtemperature->valuedouble;
	double humidity = jhumidity->valuedouble;
	int battery = jbattery->valueint;
	time_t timestamp = jtimestamp->valueint;

	if (strcmp(device_id, "") == 0 || humidity < 0 || humidity > 100 || battery < 0 || battery > 100 || timestamp < 0)
	{
		cJSON_Delete(json);
		return NULL;
	}

	Device *device = devices_find_or_create(container, device_id);

	if (device == NULL)
	{
		cJSON_Delete(json);
		return NULL;
	}

	device->temperature = temperature;
	device->humidity = humidity;
	device->battery = battery;
	device->timestamp = timestamp;

	cJSON_Delete(json);

	return device;
}

void devices_print_all(DeviceContainer *container, FILE *output)
{
	if (container->count <= 0)
		return;

	output_printf(output, "|--------------------------------------------------------------------------|\n");
	output_printf(output, "|%-74s|\n", "Device Summary");
	output_printf(output, "|--------------------------------------------------------------------------|\n");
	output_printf(output, "|%-17s|%-13s|%-10s|%-9s|%-8s|%-12s|\n", "Device", "Temperature", "Humidity", "Battery", "Active", "Last Update");
	output_printf(output, "|--------------------------------------------------------------------------|\n");
	for (size_t i = 0; i < container->count; i++)
	{
		int seconds = time(NULL) - container->devices[i].timestamp;

		if (seconds < 0)
			seconds = 0;

		output_printf(output, "|%17s|%13.2lf|%10.2lf|%9d|%8s|%7ds ago|\n",
					  container->devices[i].device_id,
					  container->devices[i].temperature,
					  container->devices[i].humidity,
					  container->devices[i].battery,
					  seconds < 10 ? "Active" : "Inactive",
					  seconds);
	}
	output_printf(output, "|--------------------------------------------------------------------------|\n");
	output_printf(output, "\n\n");
}