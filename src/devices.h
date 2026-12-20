#include <stdio.h>
#include <time.h>

#ifndef DEVICES_H

#define DEVICES_H

#define DEVICE_ID_MAX_LENGTH 64

typedef struct
{
	char device_id[DEVICE_ID_MAX_LENGTH];
	double temperature;
	double humidity;
	int battery;
	time_t timestamp;
} Device;

typedef struct
{
	size_t count;
	size_t capacity;
	Device *devices;
} DeviceContainer;

DeviceContainer *devices_create_container(int startCapacity);
void devices_destroy_container(DeviceContainer *device);

Device *devices_create(DeviceContainer *container, char *id);
Device *devices_find_or_create(DeviceContainer *container, char *id);

Device *devices_update(DeviceContainer *container, char *data, int data_len, char *topic_device_id);
void devices_print(Device *device, FILE *output);
void devices_print_all(DeviceContainer *container, FILE *output);

#endif