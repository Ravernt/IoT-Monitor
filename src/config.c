#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include <string.h>
#include <ctype.h>

#define LINE_SIZE 1024

static char *trim(char *s)
{
	while (isspace((unsigned char)*s))
		s++;

	char *end = s + strlen(s);

	while (end > s && isspace((unsigned char)end[-1]))
		end--;

	*end = '\0';
	return s;
}

Config *config_create()
{
	Config *config = malloc(sizeof(Config));

	if (config == NULL)
		return NULL;

	strcpy(config->host, "localhost");
	config->port = 1883;
	strcpy(config->output_file, "");

	config->high_temperature_threshold = 30;
	config->high_humidity_threshold = 80;
	config->low_battery_threshold = 20;

	return config;
}

void config_destroy(Config *config)
{
	free(config);
}

int config_load(Config *config, const char *path)
{
	if (config == NULL || path == NULL)
		return 1;

	FILE *file = fopen(path, "r");

	if (file == NULL)
		return 1;

	char line[LINE_SIZE];

	while (fgets(line, sizeof(line), file))
	{
		char *entry = trim(line);

		if (*entry == '\0' || *entry == '#')
			continue;

		char *separator = strchr(entry, '=');

		if (!separator)
			continue;

		*separator = '\0';

		char *name = trim(entry);
		char *value = trim(separator + 1);

		if (strcmp(name, "host") == 0)
			snprintf(config->host, sizeof(config->host), "%s", value);

		if (strcmp(name, "port") == 0)
			config->port = atoi(value);

		if (strcmp(name, "output_file") == 0)
			snprintf(config->output_file, sizeof(config->output_file), "%s", value);

		if (strcmp(name, "high_temperature_threshold") == 0)
			config->high_temperature_threshold = atof(value);

		if (strcmp(name, "high_humidity_threshold") == 0)
			config->high_humidity_threshold = atof(value);

		if (strcmp(name, "low_battery_threshold") == 0)
			config->low_battery_threshold = atoi(value);
	}

	fclose(file);

	return 0;
}
