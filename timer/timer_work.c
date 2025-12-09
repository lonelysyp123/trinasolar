#include "timer_work.h"
#include "main.h"
#include <stdio.h>
#include <errno.h>

// 纳秒常量
#define NSEC_PER_SEC 1000000000L
#define MSEC_PER_SEC 1000L

/**
 * @brief 内部辅助函数：将周期时间加到绝对时间上。
 */
static void timespec_add_ms(struct timespec *ts, uint32_t period_ms) {
    
    // 增加秒数部分
    ts->tv_sec += period_ms / MSEC_PER_SEC;
    
    // 增加纳秒部分
    ts->tv_nsec += (period_ms % MSEC_PER_SEC) * 1000000L;
    
    // 处理纳秒溢出
    while (ts->tv_nsec >= NSEC_PER_SEC) {
        ts->tv_sec++;
        ts->tv_nsec -= NSEC_PER_SEC;
    }
}

// ----------------------------------------------------------------------
// 接口实现
// ----------------------------------------------------------------------

int timer_init(periodic_timer_t *timer, uint32_t period_ms) {
    if (timer == NULL || period_ms == 0) {
        fprintf(stderr, "Timer initialization failed: Invalid timer pointer or zero period.\n");
        return -1;
    }
    
    // 1. 记录周期时间
    timer->period_ms = period_ms;

    // 2. 使用 CLOCK_MONOTONIC 初始化第一个唤醒时间点
    if (clock_gettime(CLOCK_MONOTONIC, &timer->next_wake_time) == -1) {
        perror("timer_init: clock_gettime failed");
        return -1;
    }
    
    // 3. 将周期时间加到当前时间上，得到第一次等待的目标时间
    timespec_add_ms(&timer->next_wake_time, period_ms);

    return 0;
}


int timer_wait(periodic_timer_t *timer) {
    if (timer == NULL) {
        fprintf(stderr, "Timer wait failed: Invalid timer pointer.\n");
        return -1;
    }
    
    // 1. 使用 CLOCK_MONOTONIC 和 TIMER_ABSTIME 等待
    // 这种等待方式会阻塞线程，直到系统单调时间达到 next_wake_time
    // 即使系统时间被修改，也不会影响这个等待过程。
    int ret = clock_nanosleep(CLOCK_MONOTONIC, 
                              TIMER_ABSTIME, 
                              &timer->next_wake_time, 
                              NULL); // 剩余时间不重要，因为是绝对时间
    
    if (ret != 0 && ret != EINTR) {
        // EINTR (被信号中断) 是可以接受并忽略的，其他错误则打印
        fprintf(stderr, "timer_wait: clock_nanosleep failed with error %d.\n", ret);
        return -1;
    }

    // 2. 更新下一个唤醒时间：为下一次循环做准备
    // 确保是基于上次的目标时间点递增，而非基于当前时间，以消除漂移。
    timespec_add_ms(&timer->next_wake_time, timer->period_ms);
    
    return 0;
}

// ----------------------------------------------------------------------
// 自定义定时器
// ----------------------------------------------------------------------

static int timer_tick = 0;

//获取定时器ticker
int timer_gettick()
{
    return timer_tick;
}

//定时器任务,timer_tick每ms增加1
static void timer_work()
{

    periodic_timer_t timer; 
    timer_init(&timer, 1);    //1ms
    while(1)
    {
        timer_wait(&timer);
        timer_tick++;
    }

}

//启动定时器
void start_timer(void)
{
    //设置分离式线程属性
    pthread_attr_t thread_attr;
    pthread_attr_init(&thread_attr);
    pthread_attr_setdetachstate(&thread_attr, PTHREAD_CREATE_DETACHED);
	
    pthread_t timer_Task = 0;
    pthread_create(&timer_Task, &thread_attr, (void *)timer_work, NULL);

}

    

	
	
	 