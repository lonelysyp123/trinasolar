/*******************************************************************************
 * Copyright (c) 2012, 2025 IBM Corp., Ian Craggs
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v2.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *   https://www.eclipse.org/legal/epl-2.0/
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial contribution
 *******************************************************************************/

#include "mqtt_work.h"
#include "timer_work.h"
// ... 其他头文件 ...

//  MQTT 发布周期
#define MQTT_PUBLISH_PERIOD_MS 1000
/**
 * @brief 计算生成 JSON 字符串所需的最大字节数。
 */
 
void *mqtt_upload_task(void *parameter)
{
    MQTTClient                client;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
     char                      topic[125];
    int                       rc;
    // ... (初始化检查和 MQTTClient_create 保持不变) ...
    if ((rc = MQTTClient_create(&client, ADDRESS, topic,
                                MQTTCLIENT_PERSISTENCE_NONE, NULL)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d. Retrying in 5 seconds...\n", rc);
    }
     conn_opts.connectTimeout    = 10;
    conn_opts.retryInterval     = 10;
    conn_opts.keepAliveInterval = 20;
    conn_opts.cleansession      = 1;
    while (1) {
        // 1. 尝试连接        
        if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
            printf("mqtt Failed to connect, return code %d \n", rc);
            sleep(5);
            continue; // 跳到下一次循环，尝试重连
             
        }
        printf("MQTT Client connected successfully. Starting  publish loop...\n");

        // 2. 连接成功：进入无限循环的发布函数
       // rc = publish_message(client, Channel_1);

        // 3. 发布函数退出（rc != 0）：断开连接，准备重连
        printf("Publish message failed (RC: %d). Disconnecting and retrying...\n", rc);

        // 断开连接
        if (MQTTClient_disconnect(client, 10000) != MQTTCLIENT_SUCCESS)
            printf("Failed to gracefully disconnect.\n");

        // 短暂等待后，外部 while(1) 循环将尝试重新连接
        sleep(2);
    }

    MQTTClient_destroy(&client);

    return NULL;
}
