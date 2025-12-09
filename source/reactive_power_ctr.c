#include "reactive_power_ctr.h"
#include "timer_work.h"
#include "algorithm.h"


//无功功率控制定时器序号
#define REACTIVE_POWER_PID_TIMER     1    //无功功率PID闭环定时器
#define REACTIVE_POWER_SLOPE_TIMER   2    //无功功率斜率计算定时器
#define VOLATE_PID_TIMER             3    //电压控制PID闭环定时器
#define VOLTAGE_DROOP_TIMER          4    //电压下垂调节计算定时器
//无功控制定时器
static int ReactivePowerCtr_timer[20]= {0};

//功率设置值变化时，立即让所有定时器超时时间到，驱动计算节拍链从新开始执行, 功能模块flag置位
static void qreset_all_timer()
{
    ReactivePowerCtr_timer[REACTIVE_POWER_PID_TIMER] =  timer_gettick() - Reactive_ClosePI.PID_Period;
    ReactivePowerCtr_timer[REACTIVE_POWER_SLOPE_TIMER] =  timer_gettick() - Reactive_Ramp.Ramp_Period;

}


// 创建并初始化PID控制器
PID_Controller qpid;

//算法周期开启标志
int qslope_cal_flag = 0;
int qpid_cal_flag = 0;

 
//无功功率设定值
static FP32 Qset1 = 0.0;

static FP32 Qset_Fixed_Local;   //无功固定设定值-本地
static FP32 Qset_Fixed_Remote;  //无功固定设定值-远程
static FP32 Qset_Curve_Local;   //无功曲线设定值-本地
static FP32 Qset_Curve_Remote;  //无功曲线设定值-远程
static FP32 Qset_Open;          //无功开环设定值
static FP32 Qset_Pf_Local;      //无功功率因数计算值-本地
static FP32 Qset_Pf_Remote;     //无功功率因数计算值-远程
static FP32 Qset_Vdroop;        //无功动态调压计算值
static FP32 Qset_FixedV_Local;  //无功固定调压计算值-本地
static FP32 Qset_FixedV_Remote; //无功固定调压计算值-远程

//固定电压设置定制
static FP32 FixedV_Local;       //固定电压设置-本地
static FP32 FixedV_Remote;      //固定电压设置-远程

//无功工作模式（固定、曲线、开环、下垂调压、固定调压），通过无功功能的投退确定
enum REACTIVE_POWER_CONTROL_MODE Q_Mode; 




 




//无功算法周期任务
void ReactivePower_Algorithm_Work(void)
{
	
    while(1)
    {
        //无功PI闭环算法   
        if((timer_gettick()  - ReactivePowerCtr_timer[REACTIVE_POWER_PID_TIMER]) >= Reactive_ClosePI.PID_Period) //PI计算周期 
        {
            
            ReactivePowerCtr_timer[REACTIVE_POWER_PID_TIMER] = timer_gettick(); //重置定时器
            qpid_cal_flag = 1;
            print_debug_reactive(" 无功PI调节一次\n");
        }	
        
         //斜率算法
        if((timer_gettick()  - ReactivePowerCtr_timer[REACTIVE_POWER_SLOPE_TIMER]) >= Reactive_Ramp.Ramp_Period) //斜率周期 
        {
            ReactivePowerCtr_timer[REACTIVE_POWER_SLOPE_TIMER] = timer_gettick(); //重置定时器
            qslope_cal_flag = 1;
            print_debug_reactive(" slope斜率计算一次\n");
        }


/*         //电压PI闭环算法   
        if((timer_gettick()  - ReactivePowerCtr_timer[VOLATE_PID_TIMER]) >= 800) //200ms周期，后期是变量
        {
            
            ReactivePowerCtr_timer[VOLATE_PID_TIMER] = timer_gettick(); //重置定时器
            print_debug_reactive("---------------电压PI调节一次\n");
        }

        //下垂电压计算
        if((timer_gettick()  - ReactivePowerCtr_timer[VOLTAGE_DROOP_TIMER]) >= 1600) //800ms周期，后期是变量
        {
            
            ReactivePowerCtr_timer[VOLTAGE_DROOP_TIMER] = timer_gettick(); //重置定时器
            print_debug_reactive("---------------voltage droop 下垂电压计算一次\n");
        } */






        usleep(1000*1);

    }
	
	
}

 
 
void ReactivePowerCtr_Work(void)
{
 
    //创建算法线程
    pthread_t ReactivePower_Algorithm_Task = 0;
    pthread_create(&ReactivePower_Algorithm_Task, NULL, (void *)ReactivePower_Algorithm_Work, NULL);

    pid_init(&qpid, 
                Reactive_ClosePI.Kp,   // Kp
                Reactive_ClosePI.Ki,   // Ki
                0,      // Kd
                Reactive_ClosePI.PID_Period, //Ts
                Reactive_ClosePI.Deadband,
                Reactive_ClosePI.Limit_Min, // 输出最小值
                Reactive_ClosePI.Limit_Max); // 输出最大值


    float Qset1 = 100.0f;
    qreset_all_timer();  //关键，可以立即启动算法链条
  
    float measure_power = 0.0f;  // 测量值
    float output = 0;
    float slope_out = 0;

    while(1)
    {
        if(qslope_cal_flag && Reactive_Ramp.Slope_Enable)   
        {
            slope_out = slope_calculate(Qset1, Reactive_Ramp.Rate_Up, Reactive_Ramp.Rate_Down, Reactive_Ramp.Ramp_Period, measure_power);  //5*1000 速度是5，周期是1000ms
            qslope_cal_flag = 0;
        }

        if(qpid_cal_flag)
        {
            output = pid_compute(&qpid, slope_out, measure_power);
            print_debug_reactive("slope_out:%f, measure_power:%f, output:%f --- %f\n", slope_out, measure_power, output,qpid.integral);
            measure_power = output;
            qpid_cal_flag = 0;
        }
        
        usleep(100*1000);


      
    }



}

 

 