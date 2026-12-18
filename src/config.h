#include <stdio.h>

#ifndef CONFIG_H

#define CONFIG_H

typedef struct
{
	char host[128];
	int port;
	char output_file[128];

	double high_temperature_threshold;
	double high_humidity_threshold;
	int low_battery_threshold;
} Config;

Config *config_create();
void config_destroy(Config *config);
int config_load(Config *config, const char *path);

#endif