#include <stdio.h>

#ifndef CONFIG_H

#define CONFIG_H

#define HOST_MAX_LENGTH 128
#define OUTPUT_MAX_LENGTH 128

typedef struct
{
	char host[HOST_MAX_LENGTH];
	int port;
	char output_file[OUTPUT_MAX_LENGTH];

	double high_temperature_threshold;
	double high_humidity_threshold;
	int low_battery_threshold;
} Config;

Config *config_create();
void config_destroy(Config *config);
int config_load(Config *config, const char *path);

#endif