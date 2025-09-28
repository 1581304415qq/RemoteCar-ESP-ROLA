#ifndef MOTOR_H
#define MOTOR_H

#include "esp_err.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 电机类型枚举
typedef enum {
    MOTOR_TYPE_DC,          // 直流电机
    MOTOR_TYPE_SERVO,       // 舵机
    MOTOR_TYPE_STEPPER,     // 步进电机
    MOTOR_TYPE_BRUSHLESS    // 无刷电机
} motor_type_t;

// 电机方向枚举
typedef enum {
    MOTOR_DIRECTION_STOP = 0,
    MOTOR_DIRECTION_FORWARD = 1,
    MOTOR_DIRECTION_BACKWARD = -1
} motor_direction_t;

// 电机状态枚举
typedef enum {
    MOTOR_STATE_STOPPED,
    MOTOR_STATE_RUNNING,
    MOTOR_STATE_BRAKING,
    MOTOR_STATE_ERROR
} motor_state_t;

// PWM配置结构体
typedef struct {
    ledc_timer_t timer_num;
    ledc_channel_t channel;
    uint32_t frequency;
    ledc_timer_bit_t duty_resolution;
} motor_pwm_config_t;

// 电机配置结构体
typedef struct {
    motor_type_t type;
    gpio_num_t pin_pwm;         // PWM控制引脚
    gpio_num_t pin_dir1;        // 方向控制引脚1
    gpio_num_t pin_dir2;        // 方向控制引脚2（可选）
    gpio_num_t pin_enable;      // 使能引脚（可选）
    motor_pwm_config_t pwm_config;
    uint32_t max_speed;         // 最大速度值
    uint32_t min_speed;         // 最小速度值
} motor_config_t;

// 电机句柄结构体
typedef struct {
    motor_config_t config;
    motor_state_t state;
    motor_direction_t direction;
    uint32_t current_speed;
    uint32_t target_speed;
    bool is_initialized;
    bool is_enabled;
} motor_handle_t;

/**
 * @brief 初始化电机
 * 
 * @param motor_handle 电机句柄指针
 * @param config 电机配置
 * @return esp_err_t 
 */
esp_err_t motor_init(motor_handle_t *motor_handle, const motor_config_t *config);

/**
 * @brief 反初始化电机
 * 
 * @param motor_handle 电机句柄指针
 * @return esp_err_t 
 */
esp_err_t motor_deinit(motor_handle_t *motor_handle);

/**
 * @brief 使能电机
 * 
 * @param motor_handle 电机句柄指针
 * @return esp_err_t 
 */
esp_err_t motor_enable(motor_handle_t *motor_handle);

/**
 * @brief 禁用电机
 * 
 * @param motor_handle 电机句柄指针
 * @return esp_err_t 
 */
esp_err_t motor_disable(motor_handle_t *motor_handle);

/**
 * @brief 设置电机速度
 * 
 * @param motor_handle 电机句柄指针
 * @param speed 速度值 (0-100%)
 * @return esp_err_t 
 */
esp_err_t motor_set_speed(motor_handle_t *motor_handle, uint32_t speed);

/**
 * @brief 设置电机方向
 * 
 * @param motor_handle 电机句柄指针
 * @param direction 方向
 * @return esp_err_t 
 */
esp_err_t motor_set_direction(motor_handle_t *motor_handle, motor_direction_t direction);

/**
 * @brief 启动电机
 * 
 * @param motor_handle 电机句柄指针
 * @param speed 速度值 (0-100%)
 * @param direction 方向
 * @return esp_err_t 
 */
esp_err_t motor_start(motor_handle_t *motor_handle, uint32_t speed, motor_direction_t direction);

/**
 * @brief 停止电机
 * 
 * @param motor_handle 电机句柄指针
 * @return esp_err_t 
 */
esp_err_t motor_stop(motor_handle_t *motor_handle);

/**
 * @brief 刹车电机
 * 
 * @param motor_handle 电机句柄指针
 * @return esp_err_t 
 */
esp_err_t motor_brake(motor_handle_t *motor_handle);

/**
 * @brief 获取电机当前速度
 * 
 * @param motor_handle 电机句柄指针
 * @return uint32_t 当前速度值
 */
uint32_t motor_get_speed(const motor_handle_t *motor_handle);

/**
 * @brief 获取电机方向
 * 
 * @param motor_handle 电机句柄指针
 * @return motor_direction_t 当前方向
 */
motor_direction_t motor_get_direction(const motor_handle_t *motor_handle);

/**
 * @brief 获取电机状态
 * 
 * @param motor_handle 电机句柄指针
 * @return motor_state_t 当前状态
 */
motor_state_t motor_get_state(const motor_handle_t *motor_handle);

/**
 * @brief 渐进调速
 * 
 * @param motor_handle 电机句柄指针
 * @param target_speed 目标速度
 * @param step_size 每次调节的步长
 * @param step_delay_ms 每步之间的延时
 * @return esp_err_t 
 */
esp_err_t motor_ramp_speed(motor_handle_t *motor_handle, uint32_t target_speed, 
                          uint32_t step_size, uint32_t step_delay_ms);

#ifdef __cplusplus
}
#endif

#endif // MOTOR_H
