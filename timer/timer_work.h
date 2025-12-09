#ifndef PERIODIC_TIMER_H
#define PERIODIC_TIMER_H

#include <time.h>
#include <stdint.h>

// ----------------------------------------------------------------------
// 1. 结构体定义：用于存储每个定时器的状态
// ----------------------------------------------------------------------

/**
 * @brief 用于维护周期性定时器状态的结构体。
 * * 存储下一个预期的唤醒时间点，以消除时间漂移。
 */
typedef struct {
    struct timespec next_wake_time;
    uint32_t period_ms; // 设定的周期时间 (毫秒)
} periodic_timer_t;

// ----------------------------------------------------------------------
// 2. 接口函数声明
// ----------------------------------------------------------------------

/**
 * @brief 初始化周期性定时器。
 * * @param timer 指向 periodic_timer_t 结构体的指针。
 * @param period_ms 设定的周期时间 (毫秒)。
 * @return int 成功返回 0，失败返回 -1。
 */
int timer_init(periodic_timer_t *timer, uint32_t period_ms);

/**
 * @brief 等待直到距离上次调用 timer_wait 恰好达到设定的周期时间。
 * * 使用 CLOCK_MONOTONIC (抗系统时间修改) 和 TIMER_ABSTIME (消除漂移)。
 * * @param timer 指向已初始化的 periodic_timer_t 结构体的指针。
 * @return int 成功返回 0，失败返回 -1。
 */
int timer_wait(periodic_timer_t *timer);

// ----------------------------------------------------------------------
// 3. 自定义定时器
// ----------------------------------------------------------------------
/**
 * @brief 启动系统的1ms定时器
 * *  
 * * @param 
 * @return  
 */
void start_timer(void);

/**
 * @brief 获取tick
 * *  
 * * @param 
 * @return  
 */
int timer_gettick();

























#endif // PERIODIC_TIMER_H