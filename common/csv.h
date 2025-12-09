#ifndef CSV_H
#define CSV_H

#include "stdio.h"
#include "modbus/modbus.h"

#define MAX_POINTS 500

typedef struct {
    int address;
    int function_code;
    int size_bits;
    char param_name[50];
    char param_type[50];
} ModbusPoint;

int parse_pointmap_old(const char *filename, ModbusPoint points[]);

int parse_pointmap_new(const char *filename, modbus_mapping_t* mapping);

#endif // CSV_H
