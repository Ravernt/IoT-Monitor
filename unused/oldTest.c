#include <stdio.h>
#include <mosquitto.h>
#include "devices.h"
#include <signal.h>
#include <windows.h>

DeviceContainer *device_container;
int keep_running = 1;
int connected = 0;

void on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg)
{
	if (!connected)
		return;

	(void)mosq;
	(void)obj;
	(void)msg;

	devices_update(device_container, (char *)msg->payload, msg->payloadlen);
	devices_print_all(device_container);
}

void stop_running(int value)
{
	(void)value;

	keep_running = 0;
}

void on_disconnect(struct mosquitto *mosq, void *obj, int rc)
{
	(void)mosq;
	(void)obj;
	(void)rc;

	printf("Disconnected\n");
	connected = 0;
}

int main()
{
	mosquitto_lib_init();

	int rc;
	struct mosquitto *mosq = mosquitto_new("test_client", false, NULL);

	if (mosq == NULL)
	{
		printf("Failed to create client\n");
		mosquitto_lib_cleanup();
		return 1;
	}

	mosquitto_message_callback_set(mosq, on_message);
	mosquitto_disconnect_callback_set(mosq, on_disconnect);

	rc = mosquitto_connect(mosq, "localhost", 1883, 60);

	if (rc == MOSQ_ERR_SUCCESS)
	{
		printf("Connected to MQTT broker!\n");
		connected = true;

		rc = mosquitto_subscribe(mosq, NULL, "iot/devices/+/telemetry", 0);

		if (rc)
		{
			printf("Failed to subscribe error code %d\n", rc);
			mosquitto_destroy(mosq);
			mosquitto_lib_cleanup();
			return 1;
		}

		signal(SIGINT, stop_running);

		device_container = devices_create_container(1);

		printf("Press ENTER to stop...\n");
		mosquitto_loop_start(mosq);

		while (keep_running)
		{
			if (!connected)
			{
				printf("Retrying to reconnect...\n");

				rc = mosquitto_reconnect(mosq);

				if (rc == MOSQ_ERR_SUCCESS)
				{
					connected = true;
					printf("Reconnected\n");
				}
				else
					printf("Failed\n");
			}
			else
			{
				Sleep(4000);
				rc = mosquitto_disconnect(mosq);

				if (rc != 0)
					printf("Failed to disconnect: %s\n", mosquitto_strerror(rc));
				else
					printf("Disconnect success!\n");

				Sleep(50);
			}
		}

		printf("Stopping running...");

		devices_destroy_container(device_container);
		mosquitto_loop_stop(mosq, true);
		mosquitto_disconnect(mosq);
		mosquitto_destroy(mosq);
		mosquitto_lib_cleanup();
	}
	else
	{
		printf("Connection failed: %s\n", mosquitto_strerror(rc));
		mosquitto_disconnect(mosq);
		mosquitto_destroy(mosq);
		mosquitto_lib_cleanup();
		return 1;
	}

	return 0;
}