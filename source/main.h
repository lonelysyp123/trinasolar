#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>  


//通用打印
//#define PRINT_ERROR 1   // 错误信息 
//#define PRINT_WARN  0   // 警告信息
/* // 错误信息打印 
#define print_error(...) do { \
    if (PRINT_ERROR) printf("[ERROR] " __VA_ARGS__); \
} while(0)
// 警告信息打印
#define print_warn(...) do { \
    if (PRINT_WARN) printf("[WARN] " __VA_ARGS__); \
} while(0) */

// 调试信息打印
#define PRINT_DEBUG 1   // 调试信息

#define print_debug(...) do { \
    if (PRINT_DEBUG) printf("[DEBUG] " __VA_ARGS__); \
} while(0)


//方便有功调节和无功调节独立运行 打印信息
#define PRINT_DEBUG_ACTIVE    0
#define PRINT_DEBUG_REACTIVE  1

#define print_debug_active(...) do { \
    if (PRINT_DEBUG_ACTIVE) printf("[ACTIVE] " __VA_ARGS__); \
} while(0)
#define print_debug_reactive(...) do { \
    if (PRINT_DEBUG_REACTIVE) printf("[REACTIVE] " __VA_ARGS__); \
} while(0)



//使能值
#define ENABLE 1
#define DISABLE 0


//通用类型
typedef unsigned char  BOOLEAN;
typedef unsigned char  INT8U;
typedef signed   char  INT8S;
typedef unsigned short INT16U;
typedef signed   short INT16S;
typedef unsigned int   INT32U;
typedef signed   int   INT32S;
typedef float          FP32;
typedef double         FP64;
typedef long long int  INT64U;

//限幅
#define MIN(a, b) ((a) < (b) ? (a) : (b))

//清0数组
#define bzero_all(x)  memset(x,0,sizeof(x))
 
//全局时间戳
extern struct tm tm_m;

// ----------------------------------------------------------------------
//  
// ----------------------------------------------------------------------

//系统运行模式，需要和有功/无功工作模式的 远程/本地 校核生效
enum SYSTEM_RUN_MODE  
{
  LOCAL_MODE = 0,    	//本地模式
  REMOTE_MODE,       	//远程模式
 
};

//调度中断控制方式
enum RTU_COMM_OUTAGE  
{
  ZERO_OUTPUT = 0,    	//保持功率
  HOLDING,       	    //下发0功率
};

//有功、无功优先级选择
enum POWER_PRIORITY_TYPE  
{
  ACTIVE_POWER = 0,    	    //有功优先
  REACTIVE_POWER,       	//无功优先
};

//有功工作模式
enum ACTIVE_POWER_CONTROL_MODE  
{
  P_LOCAL_MODE = 1,    	//有功固定值控制-闭环
  P_REMOTE_MODE,       	//有功远程AGC

  P_LOCAL_CURVE_MODE,  	//有功本地曲线
  P_REMOTE_CURVE_MODE, 	//有功远程AGC曲线
  
  P_OPEN_MODE			//有功固定值控制-开环
};

//无功工作模式
enum REACTIVE_POWER_CONTROL_MODE  
{
  Q_LOCAL_MODE = 1,    	//无功固定值控制-闭环
  Q_REMOTE_MODE,       	//无功远程AGC
  Q_LOCAL_CURVE_MODE,  	//无功本地曲线
  Q_REMOTE_CURVE_MODE, 	//无功远程AGC曲线
  Q_OPEN_MODE,			//无功固定值控制-开环

  Q_LOCAL_PF_MODE,    	//本地功率因数调节
  Q_REMOTE_PF_MODE,     //远程率因数调节

  VOL_VDROOP_MODE,    	//电压下垂控制

  VOL_LOCAL_MODE,    	//电压本地固定值控制
  VOL_REMOTE_MODE,      //电压远程固定值控制
};

 //斜率参数
 typedef struct 
 {
    BOOLEAN Slope_Enable; //斜率使能
    FP32 Ramp_Period;     //斜率计算周期
    FP32 Rate_Up;         //斜率上升速度 
    FP32 Rate_Down;       //斜率下降速度
} Slope_Para; 

//PID参数
 typedef struct 
 {
    FP32 PID_Period;  //PID调节周期
    FP32 Kp;          //PID调节Kp
    FP32 Ki;          //PID调节Ki
    FP32 Deadband;    //PID调节死区
    FP32 Limit_Max;   //PID输出限幅上限
    FP32 Limit_Min;   //PID输出限幅下限
} PID_Para; 


#define CURVE_NODE_MAX 96 //96个时间段
 //计划曲线单个节点
 typedef struct 
 {
    struct tm start; //时间结构体 2022 07 25 17 23 12
    //struct tm stop;  
    FP32 Power;
} curve_node; 


 //测量值带滤波系数
 typedef struct 
 {
    FP32 Pre_Measure_Raw;    //上一轮测量值
    FP32 Measure_Raw;        //本轮测量值
    FP32 Measure_Filter;     //滤波系数，数据库配置

} measure_value; 

// ----------------------------------------------------------------------
// （1-1）电站参数
// ----------------------------------------------------------------------
extern enum SYSTEM_RUN_MODE System_Mode;           //系统的运行模式 远程/本地 
extern enum RTU_COMM_OUTAGE RTU_Comm_Outage_Deal;  //调度中断时保持功率/0输出
extern enum POWER_PRIORITY_TYPE Power_Priority;    //有功/无功优先级选择 
extern FP32 Plant_POI_Capacity;                    //并网点容量 (比如300MW/600MWh储能电站，这个值就填300000；如果是混合电站，可能涉及到并网点的具体限制值)
extern FP32 Plant_PF_Limit;                        //电站功率因数限制 0.95  代表功率因数范围[0.95, 1] 和 [-1, -0.95]

extern FP32 PCS_Branch_Active_Normal;              //PCS支路有功额定容量kW，(5MW机型，2支路，这个值就填2500）
extern FP32 PCS_Branch_Reactive_Normal;            //PCS支路无功额定容量kVar(5MW机型，2支路，如果无功输出系数为0.5，这个值就填1250）
extern FP32 PCS_Branch_Number;                     //PCS支路数量

extern FP32 SOC_Low;                               //SOC下限 默认5%
extern FP32 SOC_High;                              //SOC上限 默认95%
// ---------------------------------------------------------------------
// （1-2）有功固定值控制参数
// ----------------------------------------------------------------------
extern BOOLEAN ActivePower_Fixed_Enable;	            //有功固定值控制使能
extern BOOLEAN ActivePower_Fixed_OpenLoop;	            //开环控制标志位，默认0 闭环
extern BOOLEAN ActivePower_Fixed_Type;	                //0 本地(默认); 1 远程
 
// ----------------------------------------------------------------------
// （1-3）有功曲线控制参数 
// ----------------------------------------------------------------------
extern BOOLEAN Active_Curve_Enable;	         //有功曲线控制使能
extern BOOLEAN Active_Curve_Type;	             //0 本地(默认); 1 远程
extern curve_node Active_Curve_Local[CURVE_NODE_MAX];  //本地曲线
extern curve_node Active_Curve_Remote[CURVE_NODE_MAX]; //远程曲线
//死区控制放在有功pid参数里面

// ----------------------------------------------------------------------
// （1-4）一次调频参数
// ----------------------------------------------------------------------
extern BOOLEAN Frequency_Regulation_Enable;	        //一次调频使能位(调频总开关)
extern BOOLEAN Over_Frequency_Enable;	                //过频调节(过频分开关)
extern BOOLEAN Under_Frequency_Enable;	                //欠频调节(欠频分开关)
extern FP32 Plant_Normal_Frequency;                    //电站额定频率

extern FP32 Frequency_Regulation_Type;                 //电站调频类型：3段/5端
//三段式调频
extern FP32 FO_Droop1;         //三段过频调差率δ1_1，如果斜率相同 δ1_1 = δ1_2
extern FP32 FU_Droop1;         //三段欠频调差率δ1_2 
extern FP32 Deadband_Fre1;     //三段式调频死区
//五段式调频
extern FP32 FO_Droop2;         //五段过频调差率δ2_1，如果斜率相同 δ2_1 = δ2_2
extern FP32 FU_Droop2;         //五段欠频调差率δ2_2
extern FP32 Deadband_Fre2;     //五段式调频死区

extern FP32 Plant_ActivePower_Export;        //并网点最大输出有功功率PA，一般等于Plant_POI_Capacity
extern FP32 Plant_ActivePower_Import;        //并网点最大吸收有功功率PB，一般等于Plant_POI_Capacity
extern FP32 Plant_ActivePower_Export_Limit;              //输出功率限幅系数  
extern FP32 Plant_ActivePower_Import_Limit;              //吸收功率限幅系数  

// ----------------------------------------------------------------------
// （1-5）视在功率限幅使能
// ----------------------------------------------------------------------
extern BOOLEAN Apparent_Limit_Enable; //视在功率限幅使能
//最大视在功率一般取 Plant_POI_Capacity 

// ----------------------------------------------------------------------
// （1-6）斜率设置，单独页面设置
// ----------------------------------------------------------------------
extern Slope_Para Active_Ramp;     //有功斜率
extern Slope_Para Reactive_Ramp;   //无功斜率
extern Slope_Para Voltage_Ramp;    //电压斜率

// ----------------------------------------------------------------------
// （1-7）PID控制器配置 
// ----------------------------------------------------------------------
extern PID_Para Active_ClosePI;    //有功PID参数
extern PID_Para Reactive_ClosePI;  //无功PID参数
extern PID_Para Voltage_ClosePI;   //电压PID参数
 
// ----------------------------------------------------------------------
// （2-1）无功固定值控制参数
// ----------------------------------------------------------------------
extern BOOLEAN ReactivePower_Fixed_Enable;	            //无功固定值控制使能
extern BOOLEAN ReactivePower_Fixed_OpenLoop;	            //开环控制标志位，默认0 闭环
extern BOOLEAN ReactivePower_Fixed_Type;	                //0 本地(默认); 1 远程
 
// ----------------------------------------------------------------------
// （2-2）无功曲线控制参数 
// ----------------------------------------------------------------------
extern BOOLEAN Reactive_Curve_Enable;	             //无功功曲线控制使能
extern BOOLEAN Reactive_Curve_Type;	             //0 本地(默认); 1 远程
extern curve_node Reactive_Curve_Local[CURVE_NODE_MAX];
extern curve_node Reactive_Curve_Remote[CURVE_NODE_MAX];
 
// ----------------------------------------------------------------------
// （2-3）功率因数控制参数 
// ----------------------------------------------------------------------
extern BOOLEAN PF_Regulation_Enable;	             //功率因数控制使能
extern BOOLEAN PF_Regulation_Type;	                 //0 本地(默认); 1 远程
 
// ----------------------------------------------------------------------
// （2-4）Q(V) 下垂调压
// ----------------------------------------------------------------------
extern BOOLEAN Voltage_Droop_Regulation_Enable;   //电压下垂调压使能
extern BOOLEAN Voltage_Curve_Type;	            // 曲线1 / 曲线2   （分别有三段式 和 五段式）
extern BOOLEAN Voltage_Regulation_Type;	        // 三段式 / 五段式
extern FP32 Plant_Normal_Voltage;                  //电站额定电压

extern FP32 K1_Vdroop;                             //三段式电压调差系数
extern FP32 Deadband_Vdroop1;                      //三段式调频死区

extern FP32 K2_Vdroop;                             //五段式电压调差系数（option）
extern FP32 Deadband_Vdroop2;                      //五段式调频死区

extern FP32 Plant_ReactivePower_Export;            //并网点最大输出无功功率QA，一般等于Plant_POI_Capacity
extern FP32 Plant_ReactivePower_Import;            //并网点最大吸收无功功率QB，一般等于Plant_POI_Capacity
extern FP32 Plant_ReactivePower_Export_Limit;      //输出无功功率限幅系数  0.3
extern FP32 Plant_ReactivePower_Import_Limit;      //吸收无功功率限幅系数  0.3
  
// ----------------------------------------------------------------------
// （2-5）固定调压
// ----------------------------------------------------------------------
extern BOOLEAN Voltage_Fixed_Regulation_Enable;	//电压固定值调节使能
extern BOOLEAN Voltage_Fixed_Regulation_Type;	    //0 本地(默认); 1 远程
extern FP32 Voltage_Fixed_Low;         //电压设置上限  110% * Plant_Normal_Voltage
extern FP32 Voltage_Fixed_Low;         //电压设置下限  90% * Plant_Normal_Voltage

// ----------------------------------------------------------------------
//（3-1）实时刷新变量 
// ----------------------------------------------------------------------
extern FP32 PCS_ActivePower_Available;  //PCS实际可用容量（PCS极值总）

//电表测量值
extern measure_value Active_Measure;       //有功测量 
extern measure_value Reactive_Measure;     //无功测量 
extern measure_value PF_Measure;           //功率因数测量 
extern measure_value Vol_Measure;          //电压测量 





#endif