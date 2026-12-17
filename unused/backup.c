/*
#include <stdio.h>
#include <mosquitto.h>
#include "devices.h"

DeviceContainer *device_container;

void on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg)
{
	(void)mosq;
	(void)obj;
	(void)msg;

	printf("Received\n");
	devices_update(device_container, (char *)msg->payload);
	printf("Printing..\n");
	devices_print_all(device_container);
}

int main()
{
	mosquitto_lib_init();

	int rc;
	struct mosquitto *mosq = mosquitto_new("test_client", true, NULL);

	if (mosq == NULL)
	{
		printf("Failed to create client\n");
		mosquitto_lib_cleanup();
		return 1;
	}

	mosquitto_message_callback_set(mosq, on_message);

	rc = mosquitto_connect(mosq, "localhost", 1883, 60);

	if (rc == MOSQ_ERR_SUCCESS)
	{
		printf("Connected to MQTT broker!\n");

		rc = mosquitto_subscribe(mosq, NULL, "iot/test", 0);

		if (rc)
		{
			printf("Failed to subscribe error code %d\n", rc);
			mosquitto_destroy(mosq);
			mosquitto_lib_cleanup();
			return 1;
		}

		device_container = devices_create_container(1);

		printf("Press ENTER to stop...\n");
		mosquitto_loop_start(mosq);
		getchar();
		mosquitto_loop_stop(mosq, true);

		devices_destroy_container(device_container);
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
*/