#ifndef ALGORITHM_H
#define ALGORITHM_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>  
#include "main.h"


// PID控制器 PID控制器结构体
typedef struct {
    // 控制器参数
    float Kp;          // 比例增益
    float Ki;          // 积分增益
    float Kd;          // 微分增益
    float Ts;          // loop周期 ms
    float db;          // 死区
    
    // 输出限幅
    float output_min;  // 输出最小值
    float output_max;  // 输出最大值
    
    // 内部状态变量
    float integral;    // 积分项累积值
    float output;      // 控制器输出
} PID_Controller;

// 初始化PID控制器
void pid_init(PID_Controller *pid, float Kp, float Ki, float Kd, float period, float db, float output_min, float output_max) ;

float pid_compute(PID_Controller *pid, float setpoint, float measure_value);

//斜率算法
float slope_calculate(float setpoint, float up_speed, float down_speed, float period, float measure_value);

//滤波算法


#endif