#include "active_power_ctr.h"
#include "timer_work.h"

//有功控制定时器
static int ActivePowerCtr_timer[20]= {0};
//有功功率控制定时器序号
#define ACTIVE_POWER_PID_TIMER     1        //有功功率PID闭环定时器
#define ACTIVE_POWER_SLOPE_TIMER   2        //有功功率斜率计算定时器
#define FREQUENCY_CALCULATE_TIMER  3        //频率下垂调节计算定时器


//一次调频触发状态
#define FR_TRIGGER 1  	//一次调频触发状态
#define FR_HOLD 2		//一次调频保持状态
#define FR_IDL 3		//一次调频恢复状态

//有功静态变量
static FP32 Pset1; //有功设置动态 
static FP32 Pset2; //有功设置静态 
static FP32 Pout; //有功计算输出输出

//设置值
static FP32 Pset_Fixed_Local;   //有功固定设定值-本地
static FP32 Pset_Fixed_Remote;  //有功固定设定值-远程
static FP32 Pset_Curve_Local;   //有功曲线设定值-本地
static FP32 Pset_Curve_Remote;  //有功曲线设定值-远程
static FP32 Pset_Open;          //有功固定设定值-开环

static FP32 Pset_Frequency;     //有功调频计算设定值 

 //有功工作模式（固定、曲线、开环），通过有功功能的投退确定
enum ACTIVE_POWER_CONTROL_MODE P_Mode; 
 
//有功算法周期任务
void ActivePower_Algorithm_Work(void)
{
	
    while(1)
    {
    
        if((timer_gettick()  - ActivePowerCtr_timer[ACTIVE_POWER_PID_TIMER]) >= 200) // 
        {
            
            ActivePowerCtr_timer[ACTIVE_POWER_PID_TIMER] = timer_gettick(); //重置定时器
         }	
        
         if((timer_gettick() - ActivePowerCtr_timer[ACTIVE_POWER_SLOPE_TIMER]) >= 400) // 
        {
            
            ActivePowerCtr_timer[ACTIVE_POWER_SLOPE_TIMER] = timer_gettick(); //重置定时器
         }	

        if((timer_gettick()  - ActivePowerCtr_timer[FREQUENCY_CALCULATE_TIMER]) >= 800) // 
        {
            
            ActivePowerCtr_timer[FREQUENCY_CALCULATE_TIMER] = timer_gettick(); //重置定时器
         }

        usleep(1000);

    }
	
	
}



/**
 * @brief   
 * @note
 * @retval
 */
void ActivePowerCtr_Work(void)
{

	
	FP32 Pset_active = 0; 
	FP32 Pset_frequency = 0;
	FP32 Pvalue = 0;
	
	INT8U frequency_regulation_status = FR_IDL;		//一次调频状态
    
    //创建算法线程
    pthread_t ActivePower_Algorithm_Task = 0;
    pthread_create(&ActivePower_Algorithm_Task, NULL, (void *)ActivePower_Algorithm_Work, NULL);
	 
	//读取一次调频使能位
	if(Frequency_Regulation_Enable == ENABLE)
	{
		//初始化一次调频参数，得到一次调频曲线		
	}
	
	while(1)
    {
		 

        usleep(1000);
    }




    
}




