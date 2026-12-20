#include "devices.h"
#include <mosquitto.h>
#include "config.h"

#ifndef ALERT_H

#define ALERT_H

void alert_detect_warnings(struct mosquitto *mosq, Config *config, FILE *output, Device *device);

#endif