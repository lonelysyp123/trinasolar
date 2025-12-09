#include "main.h"
#include "timer_work.h"
#include "active_power_ctr.h"
#include "reactive_power_ctr.h"
#include "mysql_work.h"


#define IDL_TIMER     1        //空闲定时器
//策略控制定时器
static int Control_Strategy_timer[20]= {0};

//时间结构体 2022 07 25 17 23 12
struct tm tm_m;

// ----------------------------------------------------------------------
// （1-1）电站参数
// ----------------------------------------------------------------------
enum SYSTEM_RUN_MODE System_Mode;           //系统的运行模式 远程/本地 
enum RTU_COMM_OUTAGE RTU_Comm_Outage_Deal;  //调度中断时保持功率/0输出
enum POWER_PRIORITY_TYPE Power_Priority;    //有功/无功优先级选择 
FP32 Plant_POI_Capacity;                    //并网点容量 (比如300MW/600MWh储能电站，这个值就填300000；如果是混合电站，可能涉及到并网点的具体限制值)
FP32 Plant_PF_Limit;                        //电站功率因数限制 0.95  代表功率因数范围[0.95, 1] 和 [-1, -0.95]

FP32 PCS_Branch_Active_Normal;              //PCS支路有功额定容量kW，(5MW机型，2支路，这个值就填2500）
FP32 PCS_Branch_Reactive_Normal;            //PCS支路无功额定容量kVar(5MW机型，2支路，如果无功输出系数为0.5，这个值就填1250）
FP32 PCS_Branch_Number;                     //PCS支路数量

FP32 SOC_Low;                               //SOC下限 默认5%
FP32 SOC_High;                              //SOC上限 默认95%
// ---------------------------------------------------------------------
// （1-2）有功固定值控制参数
// ----------------------------------------------------------------------
BOOLEAN ActivePower_Fixed_Enable;	            //有功固定值控制使能
BOOLEAN ActivePower_Fixed_OpenLoop;	            //开环控制标志位，默认0 闭环
BOOLEAN ActivePower_Fixed_Type;	                //0 本地(默认); 1 远程
//死区控制放在有功pid参数里面

//static FP32 Pset_Fixed_Local;  定义在有功调节模块中  从web获取数据
//static FP32 Pset_Fixed_Remote; 定义在有功调节模块中  从前置机获取数据
//static FP32 Pset_open;   定义在有功调节模块中  从web获取数据

// ----------------------------------------------------------------------
// （1-3）有功曲线控制参数 
// ----------------------------------------------------------------------
BOOLEAN Active_Curve_Enable;	         //有功曲线控制使能
BOOLEAN Active_Curve_Type;	             //0 本地(默认); 1 远程
curve_node Active_Curve_Local[CURVE_NODE_MAX];  //本地曲线
curve_node Active_Curve_Remote[CURVE_NODE_MAX]; //远程曲线
//死区控制放在有功pid参数里面

//static FP32 Pset_Curve_Local; //定义在有功调节模块中 从web -- 数据库 --策略进程
//static FP32 Pset_Curve_Remote; //定义在有功调节模块中 从前置机--数据库--策略进程

// ----------------------------------------------------------------------
// （1-4）一次调频参数
// ----------------------------------------------------------------------
BOOLEAN Frequency_Regulation_Enable;	        //一次调频使能位(调频总开关)
BOOLEAN Over_Frequency_Enable;	                //过频调节(过频分开关)
BOOLEAN Under_Frequency_Enable;	                //欠频调节(欠频分开关)
FP32 Plant_Normal_Frequency;                    //电站额定频率

FP32 Frequency_Regulation_Type;                 //电站调频类型：3段/5端
//三段式调频
FP32 FO_Droop1;         //三段过频调差率δ1_1，如果斜率相同 δ1_1 = δ1_2
FP32 FU_Droop1;         //三段欠频调差率δ1_2 
FP32 Deadband_Fre1;     //三段式调频死区
//五段式调频
FP32 FO_Droop2;         //五段过频调差率δ2_1，如果斜率相同 δ2_1 = δ2_2
FP32 FU_Droop2;         //五段欠频调差率δ2_2
FP32 Deadband_Fre2;     //五段式调频死区

FP32 Plant_ActivePower_Export;        //并网点最大输出有功功率PA，一般等于Plant_POI_Capacity
FP32 Plant_ActivePower_Import;        //并网点最大吸收有功功率PB，一般等于Plant_POI_Capacity
FP32 Plant_ActivePower_Export_Limit;              //输出功率限幅系数  
FP32 Plant_ActivePower_Import_Limit;              //吸收功率限幅系数  

//一次调频功能，如果需要有功斜率，在闭环有功调节中设置

//static FP32 Pset_Frequency;     //定义在有功调节模块中，通过频率调节曲线计算 

// ----------------------------------------------------------------------
// （1-5）视在功率限幅使能
// ----------------------------------------------------------------------
BOOLEAN Apparent_Limit_Enable; //视在功率限幅使能
//最大视在功率一般取 Plant_POI_Capacity 

// ----------------------------------------------------------------------
// （1-6）斜率设置，单独页面设置
// ----------------------------------------------------------------------
Slope_Para Active_Ramp;     //有功斜率
Slope_Para Reactive_Ramp;   //无功斜率
Slope_Para Voltage_Ramp;    //电压斜率

// ----------------------------------------------------------------------
// （1-7）PID控制器配置 
// ----------------------------------------------------------------------
PID_Para Active_ClosePI;    //有功PID参数
PID_Para Reactive_ClosePI;  //无功PID参数
PID_Para Voltage_ClosePI;   //电压PID参数

// ----------------------------------------------------------------------
// （1-8）滤波器配置 
// ----------------------------------------------------------------------
//Active_Measure.Measure_Filter;       //有功测量 
//Reactive_Measure.Measure_Filter;     //无功测量 
//PF_Measure.Measure_Filter;           //功率因数测量 
//Vol_Measure.Measure_Filter;          //电压测量 
   
 

 
// ----------------------------------------------------------------------
// （2-1）无功固定值控制参数
// ----------------------------------------------------------------------
BOOLEAN ReactivePower_Fixed_Enable;	            //无功固定值控制使能
BOOLEAN ReactivePower_Fixed_OpenLoop;	            //开环控制标志位，默认0 闭环
BOOLEAN ReactivePower_Fixed_Type;	                //0 本地(默认); 1 远程
//死区控制放在无功pid参数里面

//static FP32 Qset_Fixed_Local;  定义在无功调节模块中  从web获取数据
//static FP32 Qset_Fixed_Remote; 定义在无功调节模块中  从前置机获取数据
//static FP32 Qset_open;   定义在无功调节模块中  从web获取数据

// ----------------------------------------------------------------------
// （2-2）无功曲线控制参数 
// ----------------------------------------------------------------------
BOOLEAN Reactive_Curve_Enable;	             //无功功曲线控制使能
BOOLEAN Reactive_Curve_Type;	             //0 本地(默认); 1 远程
curve_node Reactive_Curve_Local[CURVE_NODE_MAX];
curve_node Reactive_Curve_Remote[CURVE_NODE_MAX];
//死区控制放在无功pid参数里面

//static FP32 Qset_Curve_local; //定义在无功调节模块中 从web -- 数据库 --策略进程
//static FP32 Qset_curve_remote; //定义在无功调节模块中 从前置机--数据库 --策略进程

// ----------------------------------------------------------------------
// （2-3）功率因数控制参数 
// ----------------------------------------------------------------------
BOOLEAN PF_Regulation_Enable;	             //功率因数控制使能
BOOLEAN PF_Regulation_Type;	                 //0 本地(默认); 1 远程
//static FP32 Qset_Pf_Local;     //定义在无功调节模块中 从web --策略进程
//static FP32 Qset_Pf_Remote;    //定义在无功调节模块中 从web --策略进程

// ----------------------------------------------------------------------
// （2-4）Q(V) 下垂调压
// ----------------------------------------------------------------------
BOOLEAN Voltage_Droop_Regulation_Enable;   //电压下垂调压使能
BOOLEAN Voltage_Curve_Type;	            // 曲线1 / 曲线2   （分别有三段式 和 五段式）
BOOLEAN Voltage_Regulation_Type;	        // 三段式 / 五段式
FP32 Plant_Normal_Voltage;                  //电站额定电压

FP32 K1_Vdroop;                             //三段式电压调差系数
FP32 Deadband_Vdroop1;                      //三段式调频死区

FP32 K2_Vdroop;                             //五段式电压调差系数（option）
FP32 Deadband_Vdroop2;                      //五段式调频死区

FP32 Plant_ReactivePower_Export;            //并网点最大输出无功功率QA，一般等于Plant_POI_Capacity
FP32 Plant_ReactivePower_Import;            //并网点最大吸收无功功率QB，一般等于Plant_POI_Capacity
FP32 Plant_ReactivePower_Export_Limit;      //输出无功功率限幅系数  0.3
FP32 Plant_ReactivePower_Import_Limit;      //吸收无功功率限幅系数  0.3
//static FP32 Qset_Vdroop;        //定义在无功调节模块中, 无功动态调压Q计算值
 
// ----------------------------------------------------------------------
// （2-5）固定调压
// ----------------------------------------------------------------------
BOOLEAN Voltage_Fixed_Regulation_Enable;	//电压固定值调节使能
BOOLEAN Voltage_Fixed_Regulation_Type;	    //0 本地(默认); 1 远程
FP32 Voltage_Fixed_High;         //电压设置上限  110% * Plant_Normal_Voltage
FP32 Voltage_Fixed_Low;         //电压设置下限  90% * Plant_Normal_Voltage
//static FP32 FixedV_Local;       //定义在无功调节模块中，从web取得
//static FP32 FixedV_Remote;      //定义在无功调节模块中，从web取得
 


// ----------------------------------------------------------------------
//（3-1）实时刷新变量 
// ----------------------------------------------------------------------
FP32 PCS_ActivePower_Available;  //PCS实际可用容量（PCS极值总）

//电表测量值
measure_value Active_Measure;       //有功测量 
measure_value Reactive_Measure;     //无功测量 
measure_value PF_Measure;           //功率因数测量 
measure_value Vol_Measure;          //电压测量 









void update_timestamp()
{
    //定期更新时间
    //时间戳相关
    time_t timer = 0;
    struct tm* tblock = NULL;

    timer = time(NULL);  //直接就是时间戳 time_t timer
    tblock = localtime(&timer);  
    tm_m.tm_year = tblock->tm_year + 1900;   
    tm_m.tm_mon = tblock->tm_mon + 1;
    tm_m.tm_mday = tblock->tm_mday;
    tm_m.tm_hour = tblock->tm_hour;
    tm_m.tm_min = tblock->tm_min;
    tm_m.tm_sec = tblock->tm_sec;
    //print_debug("%d-%d-%d %d:%d:%d\n",tm_m.tm_year, tm_m.tm_mon, tm_m.tm_mday, tm_m.tm_hour, tm_m.tm_min, tm_m.tm_sec);
    //[DEBUG] 2025-11-12 16:38:20
}


/**
 * @brief 入口主程序
 */
int main(int argc, char *argv[])
{
    printf("PPC Strategy process v1.0 start 20251121\n");
    update_timestamp();
    //启动定时器
    start_timer();


	//初始化：数据库读取P有功控制运行模式、斜率使能位、视在功率限制使能位、一次调频使能位
    Database_Maintenance();
    init_data(); //最终从数据库读取
    

    //设置分离式线程属性
    pthread_attr_t thread_attr;
    pthread_attr_init(&thread_attr);
    pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_DETACHED);

    pthread_t ActivePowerCtr_Task = 0;
	pthread_t ReactivePowerCtr_Task = 0;
	
    //有功任务
    pthread_create(&ActivePowerCtr_Task, &thread_attr, (void *)ActivePowerCtr_Work, NULL);
    usleep(1000);
	
    //无功任务
    pthread_create(&ReactivePowerCtr_Task, &thread_attr, (void *)ReactivePowerCtr_Work, NULL);
    usleep(1000);	
	
	
	
    while (1)
    {
        if((timer_gettick()  - Control_Strategy_timer[IDL_TIMER]) >= 1000)  // 间隔5s打印
        {
            
            Control_Strategy_timer[IDL_TIMER] = timer_gettick(); //重置定时器
            //更新时间戳
            update_timestamp();
            

        }	

         usleep(1000);	
	    
    }


    exit(0);
}







    
