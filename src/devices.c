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
		container->capacity++;

		Device *temp = realloc(container->devices, container->capacity * sizeof(Device));

		if (temp == NULL)
			return NULL;

		container->devices = temp;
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
	if (output == NULL)
		return;

	time_t currentTime = (time_t)device->timestamp;
	struct tm *time = localtime(&currentTime);

	fprintf(output, "[%02d:%02d:%02d] Device: %s\n", time->tm_hour, time->tm_min, time->tm_sec, device->device_id);
	fprintf(output, "Temperature: %.1lf C\n", device->temperature);
	fprintf(output, "Humidity:    %.1lf %%\n", device->humidity);
	fprintf(output, "Battery:     %d %%\n", device->battery);
	fprintf(output, "\n");
}

Device *devices_update(DeviceContainer *container, char *data_ptr, int data_len)
{
	char *data = malloc(data_len + 1);

	if (data == NULL)
		return NULL;

	memcpy(data, data_ptr, data_len);
	data[data_len] = '\0';

	cJSON *json = cJSON_Parse(data);

	free(data);
	cJSON *item = NULL;

	if (json == NULL)
	{
		cJSON_Delete(json);
		return NULL;
	}

	item = cJSON_GetObjectItemCaseSensitive(json, "device_id");

	if (!cJSON_IsString(item))
	{
		cJSON_Delete(json);
		return NULL;
	}

	char *device_id = item->valuestring;

	Device *device = devices_find_or_create(container, device_id);

	if (device == NULL)
	{
		cJSON_Delete(json);
		return NULL;
	}

	item = cJSON_GetObjectItemCaseSensitive(json, "temperature");
	if (cJSON_IsNumber(item))
		device->temperature = item->valuedouble;

	item = cJSON_GetObjectItemCaseSensitive(json, "humidity");
	if (cJSON_IsNumber(item))
		device->humidity = item->valuedouble;

	item = cJSON_GetObjectItemCaseSensitive(json, "battery");
	if (cJSON_IsNumber(item))
		device->battery = item->valueint;

	item = cJSON_GetObjectItemCaseSensitive(json, "timestamp");
	if (cJSON_IsNumber(item))
		device->timestamp = item->valueint;

	cJSON_Delete(json);

	return device;
}

void devices_print_all(DeviceContainer *container)
{
	printf("\033[H\033[J");
	printf("|-----------------------------------------------------------------------|\n");
	printf("|%-71s|\n", "Device Summary");
	printf("|-----------------------------------------------------------------------|\n");
	printf("|%-20s|%-11s|%-8s|%-7s|%-8s|%-12s|\n", "Device", "Temperature", "Humidity", "Battery", "Active", "Last Update");
	printf("|-----------------------------------------------------------------------|\n");
	for (size_t i = 0; i < container->count; i++)
	{
		int seconds = time(NULL) - container->devices[i].timestamp;

		printf("|%20s|%11.2lf|%8.2lf|%7d|%8s|%7ds ago|\n",
			   container->devices[i].device_id,
			   container->devices[i].temperature,
			   container->devices[i].humidity,
			   container->devices[i].battery,
			   seconds < 1 ? "Active" : "Inactive",
			   seconds);
	}
	printf("|-----------------------------------------------------------------------|\n");
	printf("\n\n");
}