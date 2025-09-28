#ifndef CAR_H
#define CAR_H

#include "motor.h"
#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 汽车运动方向枚举
typedef enum {
    CAR_DIRECTION_STOP,
    CAR_DIRECTION_FORWARD,
    CAR_DIRECTION_BACKWARD,
    CAR_DIRECTION_LEFT,
    CAR_DIRECTION_RIGHT,
    CAR_DIRECTION_FORWARD_LEFT,
    CAR_DIRECTION_FORWARD_RIGHT,
    CAR_DIRECTION_BACKWARD_LEFT,
    CAR_DIRECTION_BACKWARD_RIGHT
} car_direction_t;

// 汽车转向模式
typedef enum {
    CAR_TURN_MODE_DIFFERENTIAL,  // 差速转向（一边正转一边反转）
    CAR_TURN_MODE_PIVOT,        // 原地转向（一边停止一边转动）
    CAR_TURN_MODE_RADIUS        // 半径转向（两边不同速度同向转动）
} car_turn_mode_t;

// 汽车状态枚举
typedef enum {
    CAR_STATE_STOPPED,
    CAR_STATE_MOVING_FORWARD,
    CAR_STATE_MOVING_BACKWARD,
    CAR_STATE_TURNING_LEFT,
    CAR_STATE_TURNING_RIGHT,
    CAR_STATE_BRAKING,
    CAR_STATE_ERROR
} car_state_t;

// 汽车配置结构体
typedef struct {
    motor_config_t left_motor_config;
    motor_config_t right_motor_config;
    uint32_t max_speed;              // 最大速度 (0-100%)
    uint32_t min_speed;              // 最小速度 (0-100%)
    uint32_t turn_speed_ratio;       // 转向时内侧轮速度比例 (0-100%)
    car_turn_mode_t default_turn_mode; // 默认转向模式
    uint32_t acceleration_step;      // 加速步长
    uint32_t deceleration_step;      // 减速步长
    uint32_t ramp_delay_ms;          // 渐变延时
} car_config_t;

// 汽车句柄结构体
typedef struct {
    motor_handle_t left_motor;
    motor_handle_t right_motor;
    car_config_t config;
    car_state_t state;
    car_direction_t direction;
    uint32_t current_speed;
    uint32_t target_speed;
    car_turn_mode_t current_turn_mode;
    bool is_initialized;
    bool is_enabled;
} car_handle_t;

/**
 * @brief 初始化汽车
 * 
 * @param car_handle 汽车句柄指针
 * @param config 汽车配置
 * @return esp_err_t 
 */
esp_err_t car_init(car_handle_t *car_handle, const car_config_t *config);

/**
 * @brief 反初始化汽车
 * 
 * @param car_handle 汽车句柄指针
 * @return esp_err_t 
 */
esp_err_t car_deinit(car_handle_t *car_handle);

/**
 * @brief 使能汽车
 * 
 * @param car_handle 汽车句柄指针
 * @return esp_err_t 
 */
esp_err_t car_enable(car_handle_t *car_handle);

/**
 * @brief 禁用汽车
 * 
 * @param car_handle 汽车句柄指针
 * @return esp_err_t 
 */
esp_err_t car_disable(car_handle_t *car_handle);

/**
 * @brief 汽车前进
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_forward(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车后退
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_backward(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车左转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_turn_left(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车右转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_turn_right(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车前进左转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_forward_left(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车前进右转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_forward_right(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车后退左转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_backward_left(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 汽车后退右转
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_move_backward_right(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 停止汽车
 * 
 * @param car_handle 汽车句柄指针
 * @return esp_err_t 
 */
esp_err_t car_stop(car_handle_t *car_handle);

/**
 * @brief 刹车汽车
 * 
 * @param car_handle 汽车句柄指针
 * @return esp_err_t 
 */
esp_err_t car_brake(car_handle_t *car_handle);

/**
 * @brief 设置汽车速度
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 速度 (0-100%)
 * @return esp_err_t 
 */
esp_err_t car_set_speed(car_handle_t *car_handle, uint32_t speed);

/**
 * @brief 设置转向模式
 * 
 * @param car_handle 汽车句柄指针
 * @param turn_mode 转向模式
 * @return esp_err_t 
 */
esp_err_t car_set_turn_mode(car_handle_t *car_handle, car_turn_mode_t turn_mode);

/**
 * @brief 渐进加速
 * 
 * @param car_handle 汽车句柄指针
 * @param target_speed 目标速度
 * @return esp_err_t 
 */
esp_err_t car_accelerate(car_handle_t *car_handle, uint32_t target_speed);

/**
 * @brief 渐进减速
 * 
 * @param car_handle 汽车句柄指针
 * @param target_speed 目标速度
 * @return esp_err_t 
 */
esp_err_t car_decelerate(car_handle_t *car_handle, uint32_t target_speed);

/**
 * @brief 独立控制左右电机
 * 
 * @param car_handle 汽车句柄指针
 * @param left_speed 左电机速度 (0-100%)
 * @param left_direction 左电机方向
 * @param right_speed 右电机速度 (0-100%)
 * @param right_direction 右电机方向
 * @return esp_err_t 
 */
esp_err_t car_control_motors(car_handle_t *car_handle, 
                           uint32_t left_speed, motor_direction_t left_direction,
                           uint32_t right_speed, motor_direction_t right_direction);

/**
 * @brief 获取汽车当前状态
 * 
 * @param car_handle 汽车句柄指针
 * @return car_state_t 当前状态
 */
car_state_t car_get_state(const car_handle_t *car_handle);

/**
 * @brief 获取汽车当前方向
 * 
 * @param car_handle 汽车句柄指针
 * @return car_direction_t 当前方向
 */
car_direction_t car_get_direction(const car_handle_t *car_handle);

/**
 * @brief 获取汽车当前速度
 * 
 * @param car_handle 汽车句柄指针
 * @return uint32_t 当前速度
 */
uint32_t car_get_speed(const car_handle_t *car_handle);

/**
 * @brief 获取左电机状态
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 输出速度指针
 * @param direction 输出方向指针
 * @return esp_err_t 
 */
esp_err_t car_get_left_motor_status(const car_handle_t *car_handle, 
                                   uint32_t *speed, motor_direction_t *direction);

/**
 * @brief 获取右电机状态
 * 
 * @param car_handle 汽车句柄指针
 * @param speed 输出速度指针
 * @param direction 输出方向指针
 * @return esp_err_t 
 */
esp_err_t car_get_right_motor_status(const car_handle_t *car_handle, 
                                    uint32_t *speed, motor_direction_t *direction);

#ifdef __cplusplus
}
#endif

#endif // CAR_H
