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
		{
			fprintf(stderr, "Missing '=' symbol\n");
			fclose(file);
			return 1;
		}

		*separator = '\0';

		char *name = trim(entry);
		char *value = trim(separator + 1);

		if (strcmp(name, "host") == 0)
		{
			if (strlen(value) > HOST_MAX_LENGTH)
			{
				fprintf(stderr, "Host name is too long\n");
				fclose(file);
				return 1;
			}

			snprintf(config->host, sizeof(config->host), "%s", value);
		}
		else if (strcmp(name, "port") == 0)
		{
			char *endptr;
			int port = strtol(value, &endptr, 10);

			if (endptr == value || *endptr != '\0' || port < 1 || port > 65535)
			{
				fprintf(stderr, "Invalid MQTT port\n");
				fclose(file);
				return 1;
			}

			config->port = port;
		}
		else if (strcmp(name, "output_file") == 0)
		{
			if (strlen(value) > OUTPUT_MAX_LENGTH)
			{
				fprintf(stderr, "Output file name is too long\n");
				fclose(file);
				return 1;
			}

			snprintf(config->output_file, sizeof(config->output_file), "%s", value);
		}
		else if (strcmp(name, "high_temperature_threshold") == 0)
		{
			char *endptr;
			double temperature = strtod(value, &endptr);

			if (endptr == value || *endptr != '\0')
			{
				fprintf(stderr, "Temperature threshold should be a number\n");
				fclose(file);
				return 1;
			}

			config->high_temperature_threshold = temperature;
		}
		else if (strcmp(name, "high_humidity_threshold") == 0)
		{
			char *endptr;
			double humidity = strtod(value, &endptr);

			if (endptr == value || *endptr != '\0')
			{
				fprintf(stderr, "Humidity threshold should be a number\n");
				fclose(file);
				return 1;
			}

			config->high_humidity_threshold = humidity;
		}
		else if (strcmp(name, "low_battery_threshold") == 0)
		{
			char *endptr;
			int battery = strtol(value, &endptr, 10);

			if (endptr == value || *endptr != '\0')
			{
				fprintf(stderr, "Battery threshold should be a number\n");
				fclose(file);
				return 1;
			}

			config->low_battery_threshold = battery;
		}
	}

	fclose(file);
	return 0;
}
