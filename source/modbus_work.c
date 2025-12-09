#include "modbus_work.h"
#include "modbus/modbus.h"
#include "pthread.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include "csv.h"

// 内部结构定义
struct modbus_slave_t {
    modbus_t* ctx;
    modbus_mapping_t* mb_mapping;
    pthread_mutex_t mb_mapping_mutex;
    int server_running;
    int port;
    char* pointmap_path;
};

struct modbus_client_t {
    modbus_t* ctx;
    pthread_mutex_t modbus_mutex;
    int timeout_sec;
};

// 服务器线程处理函数
static void* slave_client_handler(void* arg) {
    modbus_slave_t* slave = (modbus_slave_t*)arg;
    uint8_t query[MODBUS_TCP_MAX_ADU_LENGTH];
    int rc;

    while (slave->server_running) {
        rc = modbus_receive(slave->ctx, query);
        if (rc > 0) {
            pthread_mutex_lock(&slave->mb_mapping_mutex);
            modbus_reply(slave->ctx, query, MODBUS_TCP_MAX_ADU_LENGTH, slave->mb_mapping);
            pthread_mutex_unlock(&slave->mb_mapping_mutex);
        } else if (rc == -1) {
            break; // 客户端断开
        }
    }
    return NULL;
}

// 服务器主线程
static void* slave_main_thread(void* arg) {
    modbus_slave_t* slave = (modbus_slave_t*)arg;
    int socket_fd;
    int client_socket;

    // 创建TCP监听
    socket_fd = modbus_tcp_listen(slave->ctx, 1);
    if (socket_fd == -1) {
        fprintf(stderr, "Server listen failed: %s\n", modbus_strerror(errno));
        return NULL;
    }

    printf("Modbus TCP Server started on port %d\n", slave->port);

    while (slave->server_running) {
        client_socket = modbus_tcp_accept(slave->ctx, &socket_fd);
        if (client_socket == -1) {
            if (errno == EINTR) continue;
            fprintf(stderr, "Accept failed: %s\n", modbus_strerror(errno));
            break;
        }
        printf("Client connected\n");

        pthread_t thread;
        if (pthread_create(&thread, NULL, slave_client_handler, slave) != 0) {
            perror("pthread_create");
            close(client_socket);
        } else {
            pthread_detach(thread);
        }
    }

    close(socket_fd);
    return NULL;
}

// 初始化服务器
modbus_slave_t* modbus_slave_create(const char* ip, int port, const char* pointmap_path) {
    modbus_slave_t* slave = (modbus_slave_t*)malloc(sizeof(modbus_slave_t));
    if (!slave) return NULL;

    // 默认值
    if (port <= 0) port = 10086;
    if (!ip) ip = "0.0.0.0";

    // 创建Modbus TCP上下文
    slave->ctx = modbus_new_tcp(ip, port);
    if (!slave->ctx) {
        free(slave);
        return NULL;
    }

    // 创建寄存器映射 (0-based)
    slave->mb_mapping = modbus_mapping_new(200, 0, 200, 0);
    if (!slave->mb_mapping) {
        modbus_free(slave->ctx);
        free(slave);
        return NULL;
    }

    // 加载点表
    if (pointmap_path) {
        if (parse_pointmap_new(pointmap_path, slave->mb_mapping) != 0) {
            modbus_mapping_free(slave->mb_mapping);
            modbus_free(slave->ctx);
            free(slave);
            return NULL;
        }
    }

    // 初始化互斥锁
    pthread_mutex_init(&slave->mb_mapping_mutex, NULL);
    
    // 设置默认状态
    slave->server_running = 0;
    slave->port = port;
    slave->pointmap_path = strdup(pointmap_path ? pointmap_path : "");

    return slave;
}

int modbus_slave_start(modbus_slave_t* slave) {
    if (!slave || slave->server_running) return -1;
    
    slave->server_running = 1;
    
    pthread_t thread;
    if (pthread_create(&thread, NULL, slave_main_thread, slave) != 0) {
        slave->server_running = 0;
        return -1;
    }
    pthread_detach(thread);
    
    return 0;
}

void modbus_slave_stop(modbus_slave_t* slave) {
    if (slave && slave->server_running) {
        slave->server_running = 0;
    }
}

void modbus_slave_destroy(modbus_slave_t* slave) {
    if (!slave) return;
    
    modbus_slave_stop(slave);
    
    // 清理资源
    if (slave->mb_mapping) {
        modbus_mapping_free(slave->mb_mapping);
    }
    if (slave->ctx) {
        modbus_free(slave->ctx);
    }
    if (slave->pointmap_path) {
        free(slave->pointmap_path);
    }
    pthread_mutex_destroy(&slave->mb_mapping_mutex);
    
    free(slave);
}

int modbus_slave_set_register(modbus_slave_t* slave, int address, uint16_t value) {
    if (!slave || !slave->mb_mapping || address < 0 || address >= slave->mb_mapping->nb_registers) {
        return -1;
    }
    
    pthread_mutex_lock(&slave->mb_mapping_mutex);
    slave->mb_mapping->tab_registers[address] = value;
    pthread_mutex_unlock(&slave->mb_mapping_mutex);
    
    return 0;
}

int modbus_slave_set_bit(modbus_slave_t* slave, int address, uint8_t value) {
    if (!slave || !slave->mb_mapping || address < 0 || address >= slave->mb_mapping->nb_bits) {
        return -1;
    }
    
    pthread_mutex_lock(&slave->mb_mapping_mutex);
    slave->mb_mapping->tab_bits[address] = value;
    pthread_mutex_unlock(&slave->mb_mapping_mutex);
    
    return 0;
}

int modbus_slave_write_registers(modbus_slave_t* slave, int address, int nb, const uint16_t* values) {
    if (!slave || !slave->mb_mapping || address < 0 || address + nb > slave->mb_mapping->nb_registers) {
        return -1;
    }

    pthread_mutex_lock(&slave->mb_mapping_mutex);
    
    // 直接操作内部寄存器数组 (高效)
    for (int i = 0; i < nb; i++) {
        slave->mb_mapping->tab_registers[address + i] = values[i];
    }
    
    pthread_mutex_unlock(&slave->mb_mapping_mutex);
    return 0;
}

// Slave端批量写入线圈
int modbus_slave_write_bits(modbus_slave_t* slave, int address, int nb, const uint8_t* values) {
    if (!slave || !slave->mb_mapping || address < 0 || address + nb > slave->mb_mapping->nb_bits) {
        return -1;
    }

    pthread_mutex_lock(&slave->mb_mapping_mutex);
    
    // 直接操作内部线圈数组 (高效)
    for (int i = 0; i < nb; i++) {
        slave->mb_mapping->tab_bits[address + i] = values[i];
    }
    
    pthread_mutex_unlock(&slave->mb_mapping_mutex);
    return 0;
}


// 客户端相关实现

modbus_client_t* modbus_client_create(const char* ip, int port, int timeout_sec) {
    modbus_client_t* client = (modbus_client_t*)malloc(sizeof(modbus_client_t));
    if (!client) return NULL;

    // 默认值
    if (port <= 0) port = 10086;
    if (timeout_sec <= 0) timeout_sec = 5;

    // 创建Modbus TCP上下文
    client->ctx = modbus_new_tcp(ip, port);
    if (!client->ctx) {
        free(client);
        return NULL;
    }

    // 设置超时
    modbus_set_response_timeout(client->ctx, timeout_sec, 0);
    
    // 初始化互斥锁
    pthread_mutex_init(&client->modbus_mutex, NULL);
    
    // 保存超时设置
    client->timeout_sec = timeout_sec;
    
    // 连接服务器
    if (modbus_connect(client->ctx) == -1) {
        modbus_free(client->ctx);
        free(client);
        return NULL;
    }
    
    return client;
}

int modbus_client_read_bits(modbus_client_t* client, int address, int nb, uint8_t* dest) {
    if (!client || !dest) return -1;
    
    pthread_mutex_lock(&client->modbus_mutex);
    int rc = modbus_read_bits(client->ctx, address, nb, dest);
    pthread_mutex_unlock(&client->modbus_mutex);
    
    return rc;
}

int modbus_client_read_registers(modbus_client_t* client, int address, int nb, uint16_t* dest) {
    if (!client || !dest) return -1;
    
    pthread_mutex_lock(&client->modbus_mutex);
    int rc = modbus_read_registers(client->ctx, address, nb, dest);
    pthread_mutex_unlock(&client->modbus_mutex);
    
    return rc;
}

// Client端批量写入保持寄存器
int modbus_client_write_registers(modbus_client_t* client, int address, int nb, const uint16_t* values) {
    if (!client || !values) return -1;
    
    pthread_mutex_lock(&client->modbus_mutex);
    int rc = modbus_write_registers(client->ctx, address, nb, values);
    pthread_mutex_unlock(&client->modbus_mutex);
    
    return rc;
}

// Client端批量写入线圈
int modbus_client_write_bits(modbus_client_t* client, int address, int nb, const uint8_t* values) {
    if (!client || !values) return -1;
    
    pthread_mutex_lock(&client->modbus_mutex);
    int rc = modbus_write_bits(client->ctx, address, nb, values);
    pthread_mutex_unlock(&client->modbus_mutex);
    
    return rc;
}

void modbus_client_destroy(modbus_client_t* client) {
    if (!client) return;
    
    if (client->ctx) {
        modbus_free(client->ctx);
    }
    pthread_mutex_destroy(&client->modbus_mutex);
    
    free(client);
}
