#ifndef MODBUS_WORK_H
#define MODBUS_WORK_H

#include <stdint.h>
#include <stdbool.h>

// Modbus Slave 句柄
typedef struct modbus_slave_t modbus_slave_t;
// Modbus Client 句柄
typedef struct modbus_client_t modbus_client_t;

/**
 * 创建 Modbus TCP 服务器
 * @param ip 服务器IP地址 (NULL表示使用0.0.0.0)
 * @param port 服务器端口 (默认10086)
 * @param pointmap_path 点表配置文件路径 (如"pointmap.csv")
 * @return 服务器句柄，失败返回NULL
 */
modbus_slave_t* modbus_slave_create(
    const char* ip,
    int port,
    const char* pointmap_path
);

/**
 * 启动 Modbus TCP 服务器
 * @param slave 服务器句柄
 * @return 0成功，-1失败
 */
int modbus_slave_start(modbus_slave_t* slave);

/**
 * 停止 Modbus TCP 服务器
 * @param slave 服务器句柄
 */
void modbus_slave_stop(modbus_slave_t* slave);

/**
 * 销毁 Modbus TCP 服务器
 * @param slave 服务器句柄
 */
void modbus_slave_destroy(modbus_slave_t* slave);

/**
 * 设置保持寄存器值
 * @param slave 服务器句柄
 * @param address 寄存器地址 (0-based)
 * @param value 要设置的值
 * @return 0成功，-1失败
 */
int modbus_slave_set_register(modbus_slave_t* slave, int address, uint16_t value);

/**
 * 设置线圈值
 * @param slave 服务器句柄
 * @param address 线圈地址 (0-based)
 * @param value 要设置的值 (0/1)
 * @return 0成功，-1失败
 */
int modbus_slave_set_bit(modbus_slave_t* slave, int address, uint8_t value);

/**
 * 批量写入保持寄存器 (Slave)
 * @param slave 服务器句柄
 * @param address 起始寄存器地址 (0-based)
 * @param nb 要写入的寄存器数量
 * @param values 要写入的值数组 (大小为 nb)
 * @return 0成功，-1失败
 */
int modbus_slave_write_registers(modbus_slave_t* slave, int address, int nb, const uint16_t* values);

/**
 * 批量写入线圈 (Slave)
 * @param slave 服务器句柄
 * @param address 起始线圈地址 (0-based)
 * @param nb 要写入的线圈数量
 * @param values 要写入的值数组 (0/1, 大小为 nb)
 * @return 0成功，-1失败
 */
int modbus_slave_write_bits(modbus_slave_t* slave, int address, int nb, const uint8_t* values);


/**
 * 创建 Modbus TCP 客户端
 * @param ip 服务器IP地址
 * @param port 服务器端口 (默认10086)
 * @param timeout_sec 超时时间(秒) (默认5秒)
 * @return 客户端句柄，失败返回NULL
 */
modbus_client_t* modbus_client_create(
    const char* ip,
    int port,
    int timeout_sec
);

/**
 * 读取线圈
 * @param client 客户端句柄
 * @param address 线圈起始地址 (0-based)
 * @param nb 读取数量
 * @param dest 目标缓冲区
 * @return 实际读取数量，-1失败
 */
int modbus_client_read_bits(
    modbus_client_t* client,
    int address,
    int nb,
    uint8_t* dest
);

/**
 * 读取保持寄存器
 * @param client 客户端句柄
 * @param address 寄存器起始地址 (0-based)
 * @param nb 读取数量
 * @return 实际读取数量，-1失败
 */
int modbus_client_read_registers(
    modbus_client_t* client,
    int address,
    int nb,
    uint16_t* dest
);

/**
 * 批量写入保持寄存器 (Client)
 * @param client 客户端句柄
 * @param address 起始寄存器地址 (0-based)
 * @param nb 要写入的寄存器数量
 * @param values 要写入的值数组 (大小为 nb)
 * @return 实际写入数量，-1失败
 */
int modbus_client_write_registers(modbus_client_t* client, int address, int nb, const uint16_t* values);

/**
 * 批量写入线圈 (Client)
 * @param client 客户端句柄
 * @param address 起始线圈地址 (0-based)
 * @param nb 要写入的线圈数量
 * @param values 要写入的值数组 (0/1, 大小为 nb)
 * @return 实际写入数量，-1失败
 */
int modbus_client_write_bits(modbus_client_t* client, int address, int nb, const uint8_t* values);

/**
 * 销毁 Modbus TCP 客户端
 * @param client 客户端句柄
 */
void modbus_client_destroy(modbus_client_t* client);

#endif // MODBUS_WORK_H
