//
//  csv.c
//  modbustcp_slave
//
//  Created by 宋尹培 on 2025/11/25.
//

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "csv.h"
#include "modbus/modbus.h"

int parse_pointmap_old(const char *filename, ModbusPoint points[])
{
    FILE *fp = fopen(filename, "r");
    if (fp == NULL)
    {
        perror("无法打开指定文件");
        return -1;
    }
    
    char line[512];
    int count = 0;
    
    // 去除可能的空行和注释
    while (fgets(line, sizeof(line), fp))
    {
        // 去除换行符
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;
        
        // 解析字段
        char *token;
        char *saveptr;
        char temp_line[512];
        strcpy(temp_line, line);
        
        // 寄存器地址
        token = strtok_r(temp_line, ",", &saveptr);
        if (!token) continue;
        points[count].address = atoi(token);
        
        // 功能码
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) continue;
        if (strstr(token, "0x01") || strstr(token, "0x02"))
        {
            points[count].function_code = (strstr(token, "0x01")) ? 1 : 2;
        }
        else if (strstr(token, "0x03") || strstr(token, "0x04"))
        {
            points[count].function_code = (strstr(token, "0x03")) ? 3 : 4;
        }
        else
        {
            continue;
        }
        
        // 数据长度
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) continue;
        points[count].size_bits = atoi(token);
        
        // 参数名
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) continue;
        strncpy(points[count].param_name, token, sizeof(points[count].param_name) - 1);
        
        // 参数类型
        token = strtok_r(NULL, ",", &saveptr);
        if (!token) continue;
        strncpy(points[count].param_type, token, sizeof(points[count].param_type) - 1);
        
        count++;
    }
    
    fclose(fp);
    return count;
}

int parse_pointmap_new(const char* path, modbus_mapping_t* mapping) {
    FILE* fp = fopen(path, "r");
    if (!fp) return -1;
    
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        // 跳过注释和空行
        if (line[0] == '#' || line[0] == '\n') continue;
        
        char param_name[64];
        int address;
        if (sscanf(line, "%63[^,],%d", param_name, &address) == 2) {
            // 实际应用中，这里应该根据参数名设置映射
            // 为了简化，我们只使用地址
            if (address >= 0 && address < mapping->nb_registers) {
                // 这里可以添加对参数名的处理
                // 例如：如果param_name是"tActivePower"，设置到address
                // 但为了通用性，我们不实现具体映射
            }
        }
    }
    fclose(fp);
    return 0;
}
