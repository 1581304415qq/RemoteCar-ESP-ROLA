
//=============================================================================
// car.c 实现文件
//=============================================================================

#include "car.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "CAR";

// 内部函数声明
static esp_err_t car_update_state_from_motors(car_handle_t *car_handle);
static esp_err_t car_apply_turn_mode(car_handle_t *car_handle, uint32_t base_speed,
                                    uint32_t left_speed, uint32_t right_speed,
                                    motor_direction_t left_dir, motor_direction_t right_dir);

esp_err_t car_init(car_handle_t *car_handle, const car_config_t *config)
{
    if (car_handle == NULL || config == NULL) {
        ESP_LOGE(TAG, "Invalid parameters");
        return ESP_ERR_INVALID_ARG;
    }

    // 复制配置
    car_handle->config = *config;
    car_handle->state = CAR_STATE_STOPPED;
    car_handle->direction = CAR_DIRECTION_STOP;
    car_handle->current_speed = 0;
    car_handle->target_speed = 0;
    car_handle->current_turn_mode = config->default_turn_mode;
    car_handle->is_initialized = false;
    car_handle->is_enabled = false;

    // 初始化左电机
    esp_err_t ret = motor_init(&car_handle->left_motor, &config->left_motor_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize left motor: %s", esp_err_to_name(ret));
        return ret;
    }

    // 初始化右电机
    ret = motor_init(&car_handle->right_motor, &config->right_motor_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize right motor: %s", esp_err_to_name(ret));
        motor_deinit(&car_handle->left_motor);
        return ret;
    }

    car_handle->is_initialized = true;
    ESP_LOGI(TAG, "Car initialized successfully");

    return ESP_OK;
}

esp_err_t car_deinit(car_handle_t *car_handle)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 停止汽车
    car_stop(car_handle);

    // 反初始化电机
    motor_deinit(&car_handle->left_motor);
    motor_deinit(&car_handle->right_motor);

    car_handle->is_initialized = false;
    ESP_LOGI(TAG, "Car deinitialized");

    return ESP_OK;
}

esp_err_t car_enable(car_handle_t *car_handle)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;

    // 使能左电机
    ret = motor_enable(&car_handle->left_motor);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable left motor");
        return ret;
    }

    // 使能右电机
    ret = motor_enable(&car_handle->right_motor);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to enable right motor");
        motor_disable(&car_handle->left_motor);
        return ret;
    }

    car_handle->is_enabled = true;
    ESP_LOGI(TAG, "Car enabled");

    return ESP_OK;
}

esp_err_t car_disable(car_handle_t *car_handle)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 先停止汽车
    car_stop(car_handle);

    // 禁用电机
    motor_disable(&car_handle->left_motor);
    motor_disable(&car_handle->right_motor);

    car_handle->is_enabled = false;
    ESP_LOGI(TAG, "Car disabled");

    return ESP_OK;
}

esp_err_t car_move_forward(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    if (speed > car_handle->config.max_speed) {
        speed = car_handle->config.max_speed;
    }

    esp_err_t ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_FORWARD,
                                      speed, MOTOR_DIRECTION_FORWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_FORWARD;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_FORWARD;
    }

    ESP_LOGI(TAG, "Car moving forward at speed %lu%%", speed);
    return ret;
}

esp_err_t car_move_backward(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    if (speed > car_handle->config.max_speed) {
        speed = car_handle->config.max_speed;
    }

    esp_err_t ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_BACKWARD,
                                      speed, MOTOR_DIRECTION_BACKWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_BACKWARD;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_BACKWARD;
    }

    ESP_LOGI(TAG, "Car moving backward at speed %lu%%", speed);
    return ret;
}

esp_err_t car_turn_left(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;
    
    switch (car_handle->current_turn_mode) {
        case CAR_TURN_MODE_DIFFERENTIAL:
            ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_BACKWARD,
                                    speed, MOTOR_DIRECTION_FORWARD);
            break;
        case CAR_TURN_MODE_PIVOT:
            ret = car_control_motors(car_handle, 0, MOTOR_DIRECTION_STOP,
                                    speed, MOTOR_DIRECTION_FORWARD);
            break;
        case CAR_TURN_MODE_RADIUS:
            {
                uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
                ret = car_control_motors(car_handle, inner_speed, MOTOR_DIRECTION_FORWARD,
                                        speed, MOTOR_DIRECTION_FORWARD);
            }
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_LEFT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_TURNING_LEFT;
    }

    ESP_LOGI(TAG, "Car turning left at speed %lu%%", speed);
    return ret;
}

esp_err_t car_turn_right(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;
    
    switch (car_handle->current_turn_mode) {
        case CAR_TURN_MODE_DIFFERENTIAL:
            ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_FORWARD,
                                    speed, MOTOR_DIRECTION_BACKWARD);
            break;
        case CAR_TURN_MODE_PIVOT:
            ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_FORWARD,
                                    0, MOTOR_DIRECTION_STOP);
            break;
        case CAR_TURN_MODE_RADIUS:
            {
                uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
                ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_FORWARD,
                                        inner_speed, MOTOR_DIRECTION_FORWARD);
            }
            break;
        default:
            return ESP_ERR_INVALID_ARG;
    }

    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_RIGHT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_TURNING_RIGHT;
    }

    ESP_LOGI(TAG, "Car turning right at speed %lu%%", speed);
    return ret;
}

esp_err_t car_move_forward_left(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
    esp_err_t ret = car_control_motors(car_handle, inner_speed, MOTOR_DIRECTION_FORWARD,
                                      speed, MOTOR_DIRECTION_FORWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_FORWARD_LEFT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_FORWARD;
    }

    ESP_LOGI(TAG, "Car moving forward-left at speed %lu%%", speed);
    return ret;
}

esp_err_t car_move_forward_right(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
    esp_err_t ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_FORWARD,
                                      inner_speed, MOTOR_DIRECTION_FORWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_FORWARD_RIGHT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_FORWARD;
    }

    ESP_LOGI(TAG, "Car moving forward-right at speed %lu%%", speed);
    return ret;
}

esp_err_t car_move_backward_left(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
    esp_err_t ret = car_control_motors(car_handle, inner_speed, MOTOR_DIRECTION_BACKWARD,
                                      speed, MOTOR_DIRECTION_BACKWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_BACKWARD_LEFT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_BACKWARD;
    }

    ESP_LOGI(TAG, "Car moving backward-left at speed %lu%%", speed);
    return ret;
}

esp_err_t car_move_backward_right(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized || !car_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t inner_speed = (speed * car_handle->config.turn_speed_ratio) / 100;
    esp_err_t ret = car_control_motors(car_handle, speed, MOTOR_DIRECTION_BACKWARD,
                                      inner_speed, MOTOR_DIRECTION_BACKWARD);
    if (ret == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_BACKWARD_RIGHT;
        car_handle->current_speed = speed;
        car_handle->state = CAR_STATE_MOVING_BACKWARD;
    }

    ESP_LOGI(TAG, "Car moving backward-right at speed %lu%%", speed);
    return ret;
}

esp_err_t car_stop(car_handle_t *car_handle)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret1 = motor_stop(&car_handle->left_motor);
    esp_err_t ret2 = motor_stop(&car_handle->right_motor);

    if (ret1 == ESP_OK && ret2 == ESP_OK) {
        car_handle->direction = CAR_DIRECTION_STOP;
        car_handle->current_speed = 0;
        car_handle->target_speed = 0;
        car_handle->state = CAR_STATE_STOPPED;
        ESP_LOGI(TAG, "Car stopped");
        return ESP_OK;
    }

    ESP_LOGE(TAG, "Failed to stop car");
    return ESP_FAIL;
}

esp_err_t car_brake(car_handle_t *car_handle)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret1 = motor_brake(&car_handle->left_motor);
    esp_err_t ret2 = motor_brake(&car_handle->right_motor);

    if (ret1 == ESP_OK && ret2 == ESP_OK) {
        car_handle->current_speed = 0;
        car_handle->state = CAR_STATE_BRAKING;
        ESP_LOGI(TAG, "Car braking");
        return ESP_OK;
    }

    return ESP_FAIL;
}

esp_err_t car_set_speed(car_handle_t *car_handle, uint32_t speed)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    if (speed > car_handle->config.max_speed) {
        speed = car_handle->config.max_speed;
    }

    car_handle->current_speed = speed;
    car_handle->target_speed = speed;

    // 根据当前方向设置相应速度
    switch (car_handle->direction) {
        case CAR_DIRECTION_FORWARD:
            return car_move_forward(car_handle, speed);
        case CAR_DIRECTION_BACKWARD:
            return car_move_backward(car_handle, speed);
        case CAR_DIRECTION_LEFT:
            return car_turn_left(car_handle, speed);
        case CAR_DIRECTION_RIGHT:
            return car_turn_right(car_handle, speed);
        case CAR_DIRECTION_FORWARD_LEFT:
            return car_move_forward_left(car_handle, speed);
        case CAR_DIRECTION_FORWARD_RIGHT:
            return car_move_forward_right(car_handle, speed);
        case CAR_DIRECTION_BACKWARD_LEFT:
            return car_move_backward_left(car_handle, speed);
        case CAR_DIRECTION_BACKWARD_RIGHT:
            return car_move_backward_right(car_handle, speed);
        case CAR_DIRECTION_STOP:
        default:
            return car_stop(car_handle);
    }
}

esp_err_t car_set_turn_mode(car_handle_t *car_handle, car_turn_mode_t turn_mode)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    car_handle->current_turn_mode = turn_mode;
    ESP_LOGI(TAG, "Turn mode set to %d", turn_mode);

    return ESP_OK;
}

esp_err_t car_accelerate(car_handle_t *car_handle, uint32_t target_speed)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    if (target_speed > car_handle->config.max_speed) {
        target_speed = car_handle->config.max_speed;
    }

    uint32_t current_speed = car_handle->current_speed;
    
    while (current_speed < target_speed) {
        current_speed += car_handle->config.acceleration_step;
        if (current_speed > target_speed) {
            current_speed = target_speed;
        }
        
        car_set_speed(car_handle, current_speed);
        vTaskDelay(pdMS_TO_TICKS(car_handle->config.ramp_delay_ms));
    }

    ESP_LOGI(TAG, "Acceleration completed - Target: %lu%%", target_speed);
    return ESP_OK;
}

esp_err_t car_decelerate(car_handle_t *car_handle, uint32_t target_speed)
{
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t current_speed = car_handle->current_speed;
    
    while (current_speed > target_speed) {
        if (current_speed < car_handle->config.deceleration_step) {
            current_speed = 0;
        } else {
            current_speed -= car_handle->config.deceleration_step;
        }
        
        if (current_speed < target_speed) {
            current_speed = target_speed;
        }
        
        car_set_speed(car_handle, current_speed);
        vTaskDelay(pdMS_TO_TICKS(car_handle->config.ramp_delay_ms));
    }

    ESP_LOGI(TAG, "Deceleration completed - Target: %lu%%", target_speed);
    return ESP_OK;
}

esp_err_t car_control_motors(car_handle_t *car_handle, 
                           uint32_t left_speed, motor_direction_t left_direction,
                           uint32_t right_speed, motor_direction_t right_direction) {
    // 参数有效性检查
    if (car_handle == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // 速度范围检查 (0-100%)
    if (left_speed > 100 || right_speed > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // 限制最小速度
    if (left_speed > 0 && left_speed < car_handle->config.min_speed) {
        left_speed = car_handle->config.min_speed;
    }
    if (right_speed > 0 && right_speed < car_handle->config.min_speed) {
        right_speed = car_handle->config.min_speed;
    }
    
    // 限制最大速度
    if (left_speed > car_handle->config.max_speed) {
        left_speed = car_handle->config.max_speed;
    }
    if (right_speed > car_handle->config.max_speed) {
        right_speed = car_handle->config.max_speed;
    }
    
    // 更新电机状态（假设电机控制函数存在）
    car_handle->left_motor.current_speed = left_speed;
    car_handle->left_motor.current_direction = left_direction;
    car_handle->right_motor.current_speed = right_speed;
    car_handle->right_motor.current_direction = right_direction;
    
    // 这里可以添加实际的电机驱动代码，如PWM输出等
    
    return ESP_OK;
}

car_state_t car_get_state(const car_handle_t *car_handle) {
    if (car_handle == NULL || !car_handle->is_initialized) {
        return CAR_STATE_ERROR;
    }
    return car_handle->state;
}

car_direction_t car_get_direction(const car_handle_t *car_handle) {
    if (car_handle == NULL || !car_handle->is_initialized) {
        return CAR_DIRECTION_STOP;
    }
    return car_handle->direction;
}

uint32_t car_get_speed(const car_handle_t *car_handle) {
    if (car_handle == NULL || !car_handle->is_initialized) {
        return 0;
    }
    return car_handle->current_speed;
}

esp_err_t car_get_left_motor_status(const car_handle_t *car_handle, 
                                   uint32_t *speed, motor_direction_t *direction) {
    if (car_handle == NULL || speed == NULL || direction == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }
    
    *speed = car_handle->left_motor.current_speed;
    *direction = car_handle->left_motor.current_direction;
    return ESP_OK;
}

esp_err_t car_get_right_motor_status(const car_handle_t *car_handle, 
                                    uint32_t *speed, motor_direction_t *direction) {
    if (car_handle == NULL || speed == NULL || direction == NULL || !car_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }
    
    *speed = car_handle->right_motor.current_speed;
    *direction = car_handle->right_motor.current_direction;
    return ESP_OK;
}