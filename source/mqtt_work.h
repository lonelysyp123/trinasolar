#ifndef _MQTT_WORK_H_
#define _MQTT_WORK_H_

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClient.h"
#include "main.h"
// ...existing code...
#define ADDRESS  "tcp://127.0.0.1:1883"

#define QOS                1
#define TIMEOUT            10000L
#define AVERAGE_POINT_SIZE 12 // 预估每个点位 ("v.v, ") 占用的字节数

void *mqtt_upload_task(void *parameter);
void init_data();

#endif