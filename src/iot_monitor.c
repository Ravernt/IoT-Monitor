#include <stdio.h>
#include <stdlib.h>
#include <mosquitto.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "devices.h"
#include "alert.h"
#include "config.h"
#include <pthread.h>

sig_atomic_t keep_running = 1;
pthread_mutex_t mutex;

typedef struct
{
    DeviceContainer *container;
    FILE *output;
    Config *config;
} Application;

void stop_running(int sig)
{
    (void)sig;
    keep_running = 0;
}

void on_connect(struct mosquitto *mosq, void *obj, int rc)
{
    (void)obj;

    if (rc != 0)
    {
        fprintf(stderr, "Connection failed: %s\n", mosquitto_connack_string(rc));
        return;
    }

    printf("Connected!\n");

    int erc = mosquitto_subscribe(mosq, NULL, "iot/devices/+/telemetry", 0);
    if (erc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "Subscription failed: %s\n", mosquitto_strerror(erc));
        mosquitto_disconnect(mosq);
    }
}

void on_disconnect(struct mosquitto *mosq, void *obj, int rc)
{
    (void)mosq;
    (void)obj;
    (void)rc;

    printf("Disconnected\n");
}

char *get_device_id(char *topic)
{
    int slash_count = 0;

    char *current = topic;
    char *start = NULL;
    int len = 0;

    while (*current != '\0')
    {
        if (*current == '/')
        {
            if (slash_count < 2)
            {
                slash_count++;
                if (slash_count == 2)
                    start = current + 1;
            }
            else
            {
                break;
            }
        }
        else if (slash_count == 2)
            len++;

        current++;
    }

    if (len <= 0)
        return NULL;

    char *device_id = malloc(len + 1);
    memcpy(device_id, start, len);
    device_id[len] = '\0';
    return device_id;
}

void on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg)
{
    pthread_mutex_lock(&mutex);
    Application *app = ((Application *)obj);

    if (app == NULL || msg == NULL || msg->payload == NULL)
    {
        pthread_mutex_unlock(&mutex);
        return;
    }

    char *device_id = get_device_id(msg->topic);

    if (device_id == NULL)
    {
        pthread_mutex_unlock(&mutex);
        return;
    }

    Device *device = devices_update(app->container, (char *)msg->payload, msg->payloadlen, device_id);
    free(device_id);

    if (device == NULL)
    {
        pthread_mutex_unlock(&mutex);
        return;
    }

    devices_print(device, app->output);
    alert_detect_warnings(mosq, app->config, app->output, device);
    pthread_mutex_unlock(&mutex);
}

int parse_arguments(int argc, char *argv[], Config *config)
{
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "-h") == 0)
        {
            printf("Usage: %s [-H host] [-P port] [-o output_file]\n", argv[0]);
            return -1;
        }

        if (strcmp(argv[i], "-H") == 0)
        {
            if (i + 1 >= argc)
            {
                fprintf(stderr, "Missing argument\n");
                return 1;
            }

            char *host = argv[++i];

            if (strlen(host) > HOST_MAX_LENGTH)
            {
                fprintf(stderr, "Host name is too long\n");
                return 1;
            }

            snprintf(config->host, sizeof(config->host), "%s", host);
        }
        else if (strcmp(argv[i], "-P") == 0)
        {
            if (i + 1 >= argc)
            {
                fprintf(stderr, "Missing argument\n");
                return 1;
            }

            char *endptr;

            char *port_arg = argv[++i];

            if (strlen(port_arg) == 0)
            {
                fprintf(stderr, "Port argument can't be empty\n");
                return 1;
            }

            int port = strtol(port_arg, &endptr, 10);

            if (port_arg == endptr || *endptr != '\0' || port < 1 || port > 65535)
            {
                fprintf(stderr, "Port argument is not a number\n");
                return 1;
            }

            config->port = port;
        }
        else if (strcmp(argv[i], "-o") == 0)
        {
            if (i + 1 >= argc)
            {
                fprintf(stderr, "Missing argument\n");
                return 1;
            }

            char *output = argv[++i];

            if (strlen(output) == 0)
            {
                fprintf(stderr, "Output file name can't be empty\n");
                return 1;
            }

            if (strlen(output) > OUTPUT_MAX_LENGTH)
            {
                fprintf(stderr, "Output file name is too long\n");
                return 1;
            }

            snprintf(config->output_file, sizeof(config->output_file), "%s", output);
        }
        else
        {
            fprintf(stderr, "Command line argument '%s' doesn't exist\n", argv[i]);
            return 1;
        }
    }

    return 0;
}

int main(int argc, char *argv[])
{
    DeviceContainer *device_container = NULL;
    Config *config = NULL;
    struct mosquitto *mosq = NULL;
    Application app = {0};
    FILE *output = NULL;
    int exit_code = 1;
    int loop_started = 0;
    int mutex_initialized = 0;

    mosquitto_lib_init();
    device_container = devices_create_container(1);

    if (device_container == NULL)
    {
        fprintf(stderr, "Failed to create device container\n");
        goto cleanup;
    }

    config = config_create();

    if (config == NULL)
    {
        fprintf(stderr, "Failed to create config\n");
        goto cleanup;
    }

    if (config_load(config, "config/iot_monitor.conf") != 0)
    {
        fprintf(stderr, "Failed to load config\n");
        goto cleanup;
    }

    app.container = device_container;
    app.config = config;

    int rc = parse_arguments(argc, argv, config);
    if (rc > 0)
        goto cleanup;
    else if (rc < 0)
    {
        exit_code = 0;
        goto cleanup;
    }

    if (strcmp(config->output_file, "") != 0)
    {
        output = fopen(config->output_file, "a");

        if (output == NULL)
        {
            fprintf(stderr, "Failed to open output file\n");
            goto cleanup;
        }
    }

    app.output = output;
    mosq = mosquitto_new("iot-monitor", true, &app);

    if (mosq == NULL)
    {
        fprintf(stderr, "Failed to create client\n");
        goto cleanup;
    }

    mosquitto_connect_callback_set(mosq, on_connect);
    mosquitto_disconnect_callback_set(mosq, on_disconnect);
    mosquitto_message_callback_set(mosq, on_message);

    signal(SIGINT, stop_running);

    rc = pthread_mutex_init(&mutex, NULL);

    if (rc != 0)
    {
        fprintf(stderr, "Failed to initialize mutex\n");
        goto cleanup;
    }

    mutex_initialized = 1;

    rc = mosquitto_connect(mosq, config->host, config->port, 60);
    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "Connection error: %s\n", mosquitto_strerror(rc));
        goto cleanup;
    }

    rc = mosquitto_loop_start(mosq);

    if (rc != MOSQ_ERR_SUCCESS)
    {
        fprintf(stderr, "Failed to start MQTT loop: %s\n", mosquitto_strerror(rc));
        goto cleanup;
    }

    loop_started = 1;

    time_t last_update = 0;

    while (keep_running)
    {
        time_t current_time = time(NULL);
        if (last_update + 10 < current_time)
        {
            pthread_mutex_lock(&mutex);
            devices_print_all(app.container, app.output);
            pthread_mutex_unlock(&mutex);
            last_update = current_time;
        }

        sleep(1);
    }

    printf("\nStopping...\n");
    exit_code = 0;

cleanup:
    if (mosq != NULL)
    {
        if (loop_started)
        {
            mosquitto_loop_stop(mosq, true);
        }

        if (mutex_initialized)
            pthread_mutex_destroy(&mutex);

        mosquitto_disconnect(mosq);
        mosquitto_destroy(mosq);
    }

    if (device_container != NULL)
        devices_destroy_container(device_container);

    if (config != NULL)
        config_destroy(config);

    if (output != NULL)
        fclose(output);

    mosquitto_lib_cleanup();
    return exit_code;
}