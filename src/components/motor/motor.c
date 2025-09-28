
//=============================================================================
// motor.c 实现文件
//=============================================================================

#include "motor.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "MOTOR";

// 内部函数声明
static esp_err_t motor_configure_pwm(motor_handle_t *motor_handle);
static esp_err_t motor_configure_gpio(motor_handle_t *motor_handle);
static esp_err_t motor_update_pwm_duty(motor_handle_t *motor_handle, uint32_t duty_percent);
static esp_err_t motor_update_direction_pins(motor_handle_t *motor_handle);

esp_err_t motor_init(motor_handle_t *motor_handle, const motor_config_t *config)
{
    if (motor_handle == NULL || config == NULL) {
        ESP_LOGE(TAG, "Invalid parameters");
        return ESP_ERR_INVALID_ARG;
    }

    // 复制配置
    motor_handle->config = *config;
    motor_handle->state = MOTOR_STATE_STOPPED;
    motor_handle->direction = MOTOR_DIRECTION_STOP;
    motor_handle->current_speed = 0;
    motor_handle->target_speed = 0;
    motor_handle->is_initialized = false;
    motor_handle->is_enabled = false;

    // 配置PWM
    esp_err_t ret = motor_configure_pwm(motor_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure PWM: %s", esp_err_to_name(ret));
        return ret;
    }

    // 配置GPIO
    ret = motor_configure_gpio(motor_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure GPIO: %s", esp_err_to_name(ret));
        return ret;
    }

    motor_handle->is_initialized = true;
    ESP_LOGI(TAG, "Motor initialized successfully");

    return ESP_OK;
}

esp_err_t motor_deinit(motor_handle_t *motor_handle)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 停止电机
    motor_stop(motor_handle);
    
    // 禁用PWM通道
    ledc_stop(LEDC_LOW_SPEED_MODE, motor_handle->config.pwm_config.channel, 0);
    
    motor_handle->is_initialized = false;
    ESP_LOGI(TAG, "Motor deinitialized");

    return ESP_OK;
}

esp_err_t motor_enable(motor_handle_t *motor_handle)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    if (motor_handle->config.pin_enable != GPIO_NUM_NC) {
        gpio_set_level(motor_handle->config.pin_enable, 1);
    }

    motor_handle->is_enabled = true;
    ESP_LOGI(TAG, "Motor enabled");

    return ESP_OK;
}

esp_err_t motor_disable(motor_handle_t *motor_handle)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 先停止电机
    motor_stop(motor_handle);

    if (motor_handle->config.pin_enable != GPIO_NUM_NC) {
        gpio_set_level(motor_handle->config.pin_enable, 0);
    }

    motor_handle->is_enabled = false;
    ESP_LOGI(TAG, "Motor disabled");

    return ESP_OK;
}

esp_err_t motor_set_speed(motor_handle_t *motor_handle, uint32_t speed)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    if (speed > 100) {
        ESP_LOGW(TAG, "Speed %lu exceeds maximum, capping at 100%%", speed);
        speed = 100;
    }

    motor_handle->current_speed = speed;
    motor_handle->target_speed = speed;

    // 更新PWM占空比
    esp_err_t ret = motor_update_pwm_duty(motor_handle, speed);
    if (ret == ESP_OK && speed > 0) {
        motor_handle->state = MOTOR_STATE_RUNNING;
    }

    ESP_LOGD(TAG, "Speed set to %lu%%", speed);
    return ret;
}

esp_err_t motor_set_direction(motor_handle_t *motor_handle, motor_direction_t direction)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    motor_handle->direction = direction;
    esp_err_t ret = motor_update_direction_pins(motor_handle);

    ESP_LOGD(TAG, "Direction set to %d", direction);
    return ret;
}

esp_err_t motor_start(motor_handle_t *motor_handle, uint32_t speed, motor_direction_t direction)
{
    if (motor_handle == NULL || !motor_handle->is_initialized || !motor_handle->is_enabled) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t ret;

    // 设置方向
    ret = motor_set_direction(motor_handle, direction);
    if (ret != ESP_OK) {
        return ret;
    }

    // 设置速度
    ret = motor_set_speed(motor_handle, speed);
    if (ret != ESP_OK) {
        return ret;
    }

    motor_handle->state = MOTOR_STATE_RUNNING;
    ESP_LOGI(TAG, "Motor started - Speed: %lu%%, Direction: %d", speed, direction);

    return ESP_OK;
}

esp_err_t motor_stop(motor_handle_t *motor_handle)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 设置PWM占空比为0
    motor_update_pwm_duty(motor_handle, 0);
    motor_handle->current_speed = 0;
    motor_handle->target_speed = 0;
    motor_handle->direction = MOTOR_DIRECTION_STOP;
    motor_handle->state = MOTOR_STATE_STOPPED;

    // 更新方向引脚
    motor_update_direction_pins(motor_handle);

    ESP_LOGI(TAG, "Motor stopped");
    return ESP_OK;
}

esp_err_t motor_brake(motor_handle_t *motor_handle)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    // 短接电机两端实现刹车（如果有两个方向控制引脚）
    if (motor_handle->config.pin_dir1 != GPIO_NUM_NC && 
        motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
        gpio_set_level(motor_handle->config.pin_dir1, 1);
        gpio_set_level(motor_handle->config.pin_dir2, 1);
    }

    motor_update_pwm_duty(motor_handle, 0);
    motor_handle->current_speed = 0;
    motor_handle->state = MOTOR_STATE_BRAKING;

    ESP_LOGI(TAG, "Motor braking");
    return ESP_OK;
}

uint32_t motor_get_speed(const motor_handle_t *motor_handle)
{
    if (motor_handle == NULL) {
        return 0;
    }
    return motor_handle->current_speed;
}

motor_direction_t motor_get_direction(const motor_handle_t *motor_handle)
{
    if (motor_handle == NULL) {
        return MOTOR_DIRECTION_STOP;
    }
    return motor_handle->direction;
}

motor_state_t motor_get_state(const motor_handle_t *motor_handle)
{
    if (motor_handle == NULL) {
        return MOTOR_STATE_ERROR;
    }
    return motor_handle->state;
}

esp_err_t motor_ramp_speed(motor_handle_t *motor_handle, uint32_t target_speed, 
                          uint32_t step_size, uint32_t step_delay_ms)
{
    if (motor_handle == NULL || !motor_handle->is_initialized) {
        return ESP_ERR_INVALID_ARG;
    }

    uint32_t current_speed = motor_handle->current_speed;
    
    while (current_speed != target_speed) {
        if (current_speed < target_speed) {
            current_speed += step_size;
            if (current_speed > target_speed) {
                current_speed = target_speed;
            }
        } else {
            if (current_speed < step_size) {
                current_speed = 0;
            } else {
                current_speed -= step_size;
            }
            if (current_speed < target_speed) {
                current_speed = target_speed;
            }
        }
        
        motor_set_speed(motor_handle, current_speed);
        vTaskDelay(pdMS_TO_TICKS(step_delay_ms));
    }

    ESP_LOGI(TAG, "Ramp speed completed - Target: %lu%%", target_speed);
    return ESP_OK;
}

// 内部函数实现
static esp_err_t motor_configure_pwm(motor_handle_t *motor_handle)
{
    // 配置LEDC定时器
    ledc_timer_config_t ledc_timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = motor_handle->config.pwm_config.timer_num,
        .duty_resolution = motor_handle->config.pwm_config.duty_resolution,
        .freq_hz = motor_handle->config.pwm_config.frequency,
        .clk_cfg = LEDC_AUTO_CLK
    };
    esp_err_t ret = ledc_timer_config(&ledc_timer);
    if (ret != ESP_OK) {
        return ret;
    }

    // 配置LEDC通道
    ledc_channel_config_t ledc_channel = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = motor_handle->config.pwm_config.channel,
        .timer_sel = motor_handle->config.pwm_config.timer_num,
        .intr_type = LEDC_INTR_DISABLE,
        .gpio_num = motor_handle->config.pin_pwm,
        .duty = 0,
        .hpoint = 0
    };
    return ledc_channel_config(&ledc_channel);
}

static esp_err_t motor_configure_gpio(motor_handle_t *motor_handle)
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 0,
        .pull_down_en = 0,
        .pull_up_en = 0,
    };

    // 配置方向控制引脚
    if (motor_handle->config.pin_dir1 != GPIO_NUM_NC) {
        io_conf.pin_bit_mask |= (1ULL << motor_handle->config.pin_dir1);
    }
    if (motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
        io_conf.pin_bit_mask |= (1ULL << motor_handle->config.pin_dir2);
    }
    if (motor_handle->config.pin_enable != GPIO_NUM_NC) {
        io_conf.pin_bit_mask |= (1ULL << motor_handle->config.pin_enable);
    }

    if (io_conf.pin_bit_mask != 0) {
        esp_err_t ret = gpio_config(&io_conf);
        if (ret != ESP_OK) {
            return ret;
        }

        // 初始化引脚状态
        if (motor_handle->config.pin_dir1 != GPIO_NUM_NC) {
            gpio_set_level(motor_handle->config.pin_dir1, 0);
        }
        if (motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
            gpio_set_level(motor_handle->config.pin_dir2, 0);
        }
        if (motor_handle->config.pin_enable != GPIO_NUM_NC) {
            gpio_set_level(motor_handle->config.pin_enable, 0);
        }
    }

    return ESP_OK;
}

static esp_err_t motor_update_pwm_duty(motor_handle_t *motor_handle, uint32_t duty_percent)
{
    uint32_t max_duty = (1 << motor_handle->config.pwm_config.duty_resolution) - 1;
    uint32_t duty = (max_duty * duty_percent) / 100;
    
    esp_err_t ret = ledc_set_duty(LEDC_LOW_SPEED_MODE, 
                                  motor_handle->config.pwm_config.channel, duty);
    if (ret == ESP_OK) {
        ret = ledc_update_duty(LEDC_LOW_SPEED_MODE, 
                              motor_handle->config.pwm_config.channel);
    }
    
    return ret;
}

static esp_err_t motor_update_direction_pins(motor_handle_t *motor_handle)
{
    switch (motor_handle->direction) {
        case MOTOR_DIRECTION_FORWARD:
            if (motor_handle->config.pin_dir1 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir1, 1);
            }
            if (motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir2, 0);
            }
            break;
            
        case MOTOR_DIRECTION_BACKWARD:
            if (motor_handle->config.pin_dir1 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir1, 0);
            }
            if (motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir2, 1);
            }
            break;
            
        case MOTOR_DIRECTION_STOP:
        default:
            if (motor_handle->config.pin_dir1 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir1, 0);
            }
            if (motor_handle->config.pin_dir2 != GPIO_NUM_NC) {
                gpio_set_level(motor_handle->config.pin_dir2, 0);
            }
            break;
    }
    
    return ESP_OK;
}