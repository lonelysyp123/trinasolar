#include "active_power_ctr.h"
#include "timer_work.h"
#include "algorithm.h"




// 初始化PID控制器
void pid_init(PID_Controller *pid, float Kp, float Ki, float Kd, float period, float db, float output_min, float output_max) 
{
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->Ts = period;
    pid->db = db;
    pid->output_min = output_min;
    pid->output_max = output_max;
    
    // 初始化内部状态
    pid->integral = 0.0f;
    pid->output = 0.0f;
}

// PID计算（带限幅，带死区）
float pid_compute(PID_Controller *pid, float setpoint, float measure_value) {

    //1.计算是否到达死区
    if ((measure_value >= (setpoint - pid->db)) && (measure_value <= (setpoint + pid->db)))
    {
       
        return pid->output; //死区范围内，直接返回上次结果
    }

    // 2. 计算当前偏差
    float error = setpoint - measure_value;
    
    // 3. 计算比例项
    float proportional = pid->Kp * error;
    
    // 4. 先计算未限幅的输出
    float temp_output = proportional + pid->integral;  
    
    // 5.仅当输出未达到限幅时才累加积分
    if ((temp_output >= pid->output_min) && (temp_output <= pid->output_max))
    {
        pid->integral += pid->Ki * (pid->Ts / 1000) * error;  //优化
    }
    else
    {
        pid->integral += 0;  // 否则积分保持不变，实现抗积分饱和
    }
   
   // 6.输出未限幅的计算值
    pid->output = proportional + pid->integral;
    
    // 7.输出限幅处理
    if (pid->output > pid->output_max) 
    {
        pid->output = pid->output_max;
    }
     else if (pid->output < pid->output_min) 
    {
        pid->output = pid->output_min;
    }

    return pid->output;
}



 
/**
 * @brief 斜率计算算法
 * *  
 * * @param setpoint    目标值，主要用来做限制
 * * @param up_speed    上升斜率速率
 * * @param down_speed  下降斜率速率 
 * * @param period      斜率计算周期 ms
 * * @param measure_value  测量值
 * @return int 成功返回 0，失败返回 -1。
 */
float slope_calculate(float setpoint, float up_speed, float down_speed, float period, float measure_value)
{
    float output; 
    if(measure_value < setpoint)//上升
    {
        output = measure_value + up_speed * period/1000;
        if(output > setpoint)
        {
            output = setpoint;
        }   
    }
    else if(measure_value > setpoint)//下降
    {
        output = measure_value - down_speed * period/1000;
        if(output < setpoint)
        {
            output = setpoint;
        }   
    }
    else
    {
        output = setpoint;
    }

    return output;
}






/**
 * @brief 一阶低通滤波算法
 * *  
 * * @param       
 * * @param       

 * @return   测量值 滤波 输出值
 */

FP32 Low_Pass_Filter(measure_value *value)
{
    FP32 measure_out;
    measure_out = value->Measure_Raw * value->Measure_Filter + (1.0 - value->Measure_Filter) * value->Pre_Measure_Raw;
    return measure_out;
}

 











/**
 * @brief 计划曲线获取功率
 * *  
 * * @param       
 * * @param       
 * * @param  
 * * @param  
 * * @param  
 * @return 
 */



/**
 * @brief 一次调频算法
 * *  
 * * @param       
 * * @param       
 * * @param  
 * * @param  
 * * @param  
 * @return 
 */



/**
 * @brief Qvdroop动态调压算法
 * *  
 * * @param       
 * * @param       
 * * @param  
 * * @param  
 * * @param  
 * @return 
 */



/**
 * @brief 固定调压算法
 * *  
 * * @param       
 * * @param       
 * * @param  
 * * @param  
 * * @param  
 * @return 
 */


