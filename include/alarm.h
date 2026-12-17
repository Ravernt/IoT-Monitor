#include "devices.h"
#include <mosquitto.h>
#include "config.h"

#ifndef ALARM_H

#define ALARM_H

void detect_warnings(struct mosquitto *mosq, Config *config, FILE *output, DeviceContainer *container);

#endif