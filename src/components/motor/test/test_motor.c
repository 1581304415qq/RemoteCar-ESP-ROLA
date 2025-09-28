#include "../motor.h"

// 配置电机
motor_config_t motor_cfg = {
    .type = MOTOR_TYPE_DC,
    .pin_pwm = GPIO_NUM_18,
    .pin_dir1 = GPIO_NUM_19,
    .pin_dir2 = GPIO_NUM_21,
    .pin_enable = GPIO_NUM_22,
    .pwm_config = {
        .timer_num = LEDC_TIMER_0,
        .channel = LEDC_CHANNEL_0,
        .frequency = 1000,
        .duty_resolution = LEDC_TIMER_10_BIT
    }
};

// 初始化电机
motor_handle_t motor;
motor_init(&motor, &motor_cfg);
motor_enable(&motor);

// 控制电机
motor_start(&motor, 50, MOTOR_DIRECTION_FORWARD);  // 50%速度正转
motor_ramp_speed(&motor, 80, 5, 100);              // 渐进加速到80%
motor_stop(&motor);                                 // 停止