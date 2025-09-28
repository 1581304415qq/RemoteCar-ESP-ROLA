#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "car.h"

static const char *TAG = "CAR_EXAMPLE";

// 全局汽车句柄
static car_handle_t g_car;

//=============================================================================
// 示例1：基础汽车控制
//=============================================================================
void basic_car_control_example(void)
{
    ESP_LOGI(TAG, "=== 基础汽车控制示例 ===");
    
    // 创建汽车配置
    car_config_t car_config = {
        // 左电机配置 (L298N驱动板)
        .left_motor_config = {
            .type = MOTOR_TYPE_DC,
            .pin_pwm = GPIO_NUM_18,        // ENA引脚
            .pin_dir1 = GPIO_NUM_19,       // IN1引脚
            .pin_dir2 = GPIO_NUM_21,       // IN2引脚
            .pin_enable = GPIO_NUM_NC,     // 不使用独立使能引脚
            .pwm_config = {
                .timer_num = LEDC_TIMER_0,
                .channel = LEDC_CHANNEL_0,
                .frequency = 1000,
                .duty_resolution = LEDC_TIMER_10_BIT
            },
            .max_speed = 100,
            .min_speed = 0
        },
        // 右电机配置
        .right_motor_config = {
            .type = MOTOR_TYPE_DC,
            .pin_pwm = GPIO_NUM_22,        // ENB引脚
            .pin_dir1 = GPIO_NUM_23,       // IN3引脚
            .pin_dir2 = GPIO_NUM_25,       // IN4引脚
            .pin_enable = GPIO_NUM_NC,
            .pwm_config = {
                .timer_num = LEDC_TIMER_1,
                .channel = LEDC_CHANNEL_1,
                .frequency = 1000,
                .duty_resolution = LEDC_TIMER_10_BIT
            },
            .max_speed = 100,
            .min_speed = 0
        },
        // 汽车参数
        .max_speed = 80,                   // 限制最大速度为80%
        .min_speed = 15,                   // 最小速度15%
        .turn_speed_ratio = 60,            // 转向时内侧轮60%速度
        .default_turn_mode = CAR_TURN_MODE_RADIUS,
        .acceleration_step = 5,            // 每次加速5%
        .deceleration_step = 8,            // 每次减速8%
        .ramp_delay_ms = 100               // 渐变间隔100ms
    };

    // 初始化汽车
    esp_err_t ret = car_init(&g_car, &car_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "汽车初始化失败: %s", esp_err_to_name(ret));
        return;
    }

    // 启用汽车
    ret = car_enable(&g_car);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "汽车启用失败: %s", esp_err_to_name(ret));
        return;
    }

    ESP_LOGI(TAG, "汽车初始化完成");

    // 基础运动测试序列
    ESP_LOGI(TAG, "开始基础运动测试...");

    // 1. 前进3秒
    ESP_LOGI(TAG, "前进 - 速度50%%");
    car_move_forward(&g_car, 50);
    vTaskDelay(pdMS_TO_TICKS(3000));

    // 2. 停止1秒
    ESP_LOGI(TAG, "停止");
    car_stop(&g_car);
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 3. 后退2秒
    ESP_LOGI(TAG, "后退 - 速度40%%");
    car_move_backward(&g_car, 40);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // 4. 停止
    car_stop(&g_car);
    vTaskDelay(pdMS_TO_TICKS(500));

    ESP_LOGI(TAG, "基础运动测试完成");
}

//=============================================================================
// 示例2：转向控制
//=============================================================================
void turning_control_example(void)
{
    ESP_LOGI(TAG, "=== 转向控制示例 ===");

    // 测试不同转向模式
    car_turn_mode_t turn_modes[] = {
        CAR_TURN_MODE_RADIUS,
        CAR_TURN_MODE_PIVOT,
        CAR_TURN_MODE_DIFFERENTIAL
    };
    
    const char* mode_names[] = {
        "半径转向",
        "支点转向", 
        "差速转向"
    };

    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "测试%s模式", mode_names[i]);
        
        // 设置转向模式
        car_set_turn_mode(&g_car, turn_modes[i]);
        
        // 左转
        ESP_LOGI(TAG, "左转 - 速度45%%");
        car_turn_left(&g_car, 45);
        vTaskDelay(pdMS_TO_TICKS(1500));
        
        // 停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(500));
        
        // 右转
        ESP_LOGI(TAG, "右转 - 速度45%%");
        car_turn_right(&g_car, 45);
        vTaskDelay(pdMS_TO_TICKS(1500));
        
        // 停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }

    ESP_LOGI(TAG, "转向控制测试完成");
}

//=============================================================================
// 示例3：复合运动
//=============================================================================
void compound_movement_example(void)
{
    ESP_LOGI(TAG, "=== 复合运动示例 ===");

    // 绘制一个方形路径
    ESP_LOGI(TAG, "绘制方形路径");

    uint32_t forward_speed = 50;
    uint32_t turn_speed = 40;
    uint32_t side_time = 2000;    // 每边行驶时间
    uint32_t turn_time = 800;     // 转向时间

    for (int side = 0; side < 4; side++) {
        ESP_LOGI(TAG, "方形第%d边", side + 1);
        
        // 前进
        car_move_forward(&g_car, forward_speed);
        vTaskDelay(pdMS_TO_TICKS(side_time));
        
        // 停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(200));
        
        // 右转90度
        car_turn_right(&g_car, turn_speed);
        vTaskDelay(pdMS_TO_TICKS(turn_time));
        
        // 停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    ESP_LOGI(TAG, "方形路径完成");

    // 测试复合运动
    ESP_LOGI(TAG, "测试复合运动");

    // 前进左转
    ESP_LOGI(TAG, "前进左转");
    car_move_forward_left(&g_car, 50);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // 前进右转
    ESP_LOGI(TAG, "前进右转"); 
    car_move_forward_right(&g_car, 50);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // 后退左转
    ESP_LOGI(TAG, "后退左转");
    car_move_backward_left(&g_car, 40);
    vTaskDelay(pdMS_TO_TICKS(1500));

    // 后退右转
    ESP_LOGI(TAG, "后退右转");
    car_move_backward_right(&g_car, 40);
    vTaskDelay(pdMS_TO_TICKS(1500));

    car_stop(&g_car);
    ESP_LOGI(TAG, "复合运动测试完成");
}

//=============================================================================
// 示例4：渐进控制
//=============================================================================
void smooth_control_example(void)
{
    ESP_LOGI(TAG, "=== 渐进控制示例 ===");

    // 平滑加速测试
    ESP_LOGI(TAG, "开始平滑加速测试");
    
    // 从0加速到70%
    car_move_forward(&g_car, 0);
    ESP_LOGI(TAG, "从0%%加速到70%%");
    car_accelerate(&g_car, 70);
    
    // 保持高速2秒
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    // 减速到30%
    ESP_LOGI(TAG, "从70%%减速到30%%");
    car_decelerate(&g_car, 30);
    
    // 保持低速1秒
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // 完全停止
    ESP_LOGI(TAG, "减速到0%%停止");
    car_decelerate(&g_car, 0);
    
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 测试渐进转向
    ESP_LOGI(TAG, "测试渐进转向");
    car_turn_left(&g_car, 20);
    car_accelerate(&g_car, 60);
    vTaskDelay(pdMS_TO_TICKS(1000));
    car_decelerate(&g_car, 0);

    ESP_LOGI(TAG, "渐进控制测试完成");
}

//=============================================================================
// 示例5：独立电机控制
//=============================================================================
void independent_motor_control_example(void)
{
    ESP_LOGI(TAG, "=== 独立电机控制示例 ===");

    // 独立控制演示各种运动
    struct {
        uint32_t left_speed;
        motor_direction_t left_dir;
        uint32_t right_speed;
        motor_direction_t right_dir;
        const char* description;
        uint32_t duration_ms;
    } movements[] = {
        {50, MOTOR_DIRECTION_FORWARD, 50, MOTOR_DIRECTION_FORWARD, "直线前进", 2000},
        {30, MOTOR_DIRECTION_FORWARD, 50, MOTOR_DIRECTION_FORWARD, "弧线右转", 1500},
        {50, MOTOR_DIRECTION_FORWARD, 30, MOTOR_DIRECTION_FORWARD, "弧线左转", 1500},
        {40, MOTOR_DIRECTION_BACKWARD, 40, MOTOR_DIRECTION_FORWARD, "原地左转", 1000},
        {40, MOTOR_DIRECTION_FORWARD, 40, MOTOR_DIRECTION_BACKWARD, "原地右转", 1000},
        {0, MOTOR_DIRECTION_STOP, 50, MOTOR_DIRECTION_FORWARD, "右轮单独转动", 1000},
        {50, MOTOR_DIRECTION_FORWARD, 0, MOTOR_DIRECTION_STOP, "左轮单独转动", 1000}
    };

    for (int i = 0; i < sizeof(movements) / sizeof(movements[0]); i++) {
        ESP_LOGI(TAG, "执行: %s", movements[i].description);
        
        car_control_motors(&g_car, 
                          movements[i].left_speed, movements[i].left_dir,
                          movements[i].right_speed, movements[i].right_dir);
        
        vTaskDelay(pdMS_TO_TICKS(movements[i].duration_ms));
        
        // 短暂停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    ESP_LOGI(TAG, "独立电机控制测试完成");
}

//=============================================================================
// 示例6：状态监控
//=============================================================================
void status_monitoring_example(void)
{
    ESP_LOGI(TAG, "=== 状态监控示例 ===");

    // 状态监控函数
    auto void print_car_status(void) {
        car_state_t state = car_get_state(&g_car);
        car_direction_t direction = car_get_direction(&g_car);
        uint32_t speed = car_get_speed(&g_car);
        
        uint32_t left_speed, right_speed;
        motor_direction_t left_dir, right_dir;
        car_get_left_motor_status(&g_car, &left_speed, &left_dir);
        car_get_right_motor_status(&g_car, &right_speed, &right_dir);

        const char* state_names[] = {
            "停止", "前进", "后退", "左转", "右转", "刹车", "错误"
        };
        
        const char* direction_names[] = {
            "停止", "前进", "后退", "左转", "右转", 
            "前进左转", "前进右转", "后退左转", "后退右转"
        };

        ESP_LOGI(TAG, "汽车状态: %s, 方向: %s, 速度: %lu%%", 
                state_names[state], direction_names[direction], speed);
        ESP_LOGI(TAG, "  左电机: %lu%% %s, 右电机: %lu%% %s",
                left_speed, (left_dir == 1) ? "前进" : (left_dir == -1) ? "后退" : "停止",
                right_speed, (right_dir == 1) ? "前进" : (right_dir == -1) ? "后退" : "停止");
    }

    // 执行动作并监控状态
    ESP_LOGI(TAG, "开始状态监控测试");

    // 前进
    car_move_forward(&g_car, 60);
    vTaskDelay(pdMS_TO_TICKS(500));
    print_car_status();

    // 左转
    car_turn_left(&g_car, 45);
    vTaskDelay(pdMS_TO_TICKS(500));
    print_car_status();

    // 前进右转
    car_move_forward_right(&g_car, 55);
    vTaskDelay(pdMS_TO_TICKS(500));
    print_car_status();

    // 后退
    car_move_backward(&g_car, 40);
    vTaskDelay(pdMS_TO_TICKS(500));
    print_car_status();

    // 停止
    car_stop(&g_car);
    print_car_status();

    ESP_LOGI(TAG, "状态监控测试完成");
}

//=============================================================================
// 示例7：遥控小车任务
//=============================================================================
typedef struct {
    char command;
    uint32_t speed;
} car_command_t;

static QueueHandle_t command_queue;

void remote_control_task(void *pvParameters)
{
    car_command_t cmd;
    
    while (1) {
        if (xQueueReceive(command_queue, &cmd, portMAX_DELAY)) {
            ESP_LOGI(TAG, "收到命令: %c, 速度: %lu", cmd.command, cmd.speed);
            
            switch (cmd.command) {
                case 'W':  // 前进
                case 'w':
                    car_move_forward(&g_car, cmd.speed);
                    break;
                case 'S':  // 后退
                case 's':
                    car_move_backward(&g_car, cmd.speed);
                    break;
                case 'A':  // 左转
                case 'a':
                    car_turn_left(&g_car, cmd.speed);
                    break;
                case 'D':  // 右转
                case 'd':
                    car_turn_right(&g_car, cmd.speed);
                    break;
                case 'Q':  // 前进左转
                case 'q':
                    car_move_forward_left(&g_car, cmd.speed);
                    break;
                case 'E':  // 前进右转
                case 'e':
                    car_move_forward_right(&g_car, cmd.speed);
                    break;
                case 'Z':  // 后退左转
                case 'z':
                    car_move_backward_left(&g_car, cmd.speed);
                    break;
                case 'C':  // 后退右转
                case 'c':
                    car_move_backward_right(&g_car, cmd.speed);
                    break;
                case 'X':  // 停止
                case 'x':
                case ' ':  // 空格也是停止
                    car_stop(&g_car);
                    break;
                case 'B':  // 刹车
                case 'b':
                    car_brake(&g_car);
                    break;
                default:
                    ESP_LOGW(TAG, "未知命令: %c", cmd.command);
                    break;
            }
        }
    }
}

void remote_control_example(void)
{
    ESP_LOGI(TAG, "=== 遥控小车示例 ===");

    // 创建命令队列
    command_queue = xQueueCreate(10, sizeof(car_command_t));
    if (command_queue == NULL) {
        ESP_LOGE(TAG, "创建命令队列失败");
        return;
    }

    // 创建遥控任务
    xTaskCreate(remote_control_task, "remote_control", 4096, NULL, 5, NULL);

    // 模拟发送一些命令
    car_command_t commands[] = {
        {'W', 50},  // 前进
        {'A', 40},  // 左转
        {'E', 45},  // 前进右转
        {'S', 35},  // 后退
        {'X', 0},   // 停止
    };

    ESP_LOGI(TAG, "模拟发送遥控命令");
    for (int i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        xQueueSend(command_queue, &commands[i], 0);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

    vTaskDelay(pdMS_TO_TICKS(1000));
    ESP_LOGI(TAG, "遥控小车示例完成");
}

//=============================================================================
// 示例8：障碍物避让 (模拟)
//=============================================================================
void obstacle_avoidance_example(void)
{
    ESP_LOGI(TAG, "=== 障碍物避让示例 (模拟) ===");

    // 模拟障碍物避让行为
    for (int i = 0; i < 3; i++) {
        ESP_LOGI(TAG, "前进寻路 - 第%d次", i + 1);
        
        // 正常前进
        car_move_forward(&g_car, 50);
        vTaskDelay(pdMS_TO_TICKS(1500));
        
        // 模拟检测到障碍物，停止
        ESP_LOGI(TAG, "检测到障碍物，停止");
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(500));
        
        // 后退一点
        ESP_LOGI(TAG, "后退避让");
        car_move_backward(&g_car, 40);
        vTaskDelay(pdMS_TO_TICKS(800));
        
        // 右转寻找新路径
        ESP_LOGI(TAG, "右转寻找路径");
        car_turn_right(&g_car, 45);
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // 短暂停止
        car_stop(&g_car);
        vTaskDelay(pdMS_TO_TICKS(300));
    }
    
    // 最终停止
    car_stop(&g_car);
    ESP_LOGI(TAG, "障碍物避让示例完成");
}

//=============================================================================
// 主函数和清理
//=============================================================================
void cleanup_car(void)
{
    ESP_LOGI(TAG, "清理汽车资源");
    car_stop(&g_car);
    car_disable(&g_car);
    car_deinit(&g_car);
}

void app_main(void)
{
    ESP_LOGI(TAG, "ESP32 汽车控制示例开始");

    // 等待系统稳定
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 运行所有示例
    basic_car_control_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    turning_control_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    compound_movement_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    smooth_control_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    independent_motor_control_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    status_monitoring_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    remote_control_example();
    vTaskDelay(pdMS_TO_TICKS(2000));

    obstacle_avoidance_example();

    // 清理资源
    cleanup_car();

    ESP_LOGI(TAG, "所有示例执行完成!");

    // 保持任务运行
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}

//=============================================================================
// 附加工具函数
//=============================================================================

// 创建简化的汽车配置
car_config_t create_simple_car_config(gpio_num_t left_pwm, gpio_num_t left_dir1, gpio_num_t left_dir2,
                                      gpio_num_t right_pwm, gpio_num_t right_dir1, gpio_num_t right_dir2)
{
    car_config_t config = {
        .left_motor_config = {
            .type = MOTOR_TYPE_DC,
            .pin_pwm = left_pwm,
            .pin_dir1 = left_dir1,
            .pin_dir2 = left_dir2,
            .pin_enable = GPIO_NUM_NC,
            .pwm_config = {
                .timer_num = LEDC_TIMER_0,
                .channel = LEDC_CHANNEL_0,
                .frequency = 1000,
                .duty_resolution = LEDC_TIMER_10_BIT
            },
            .max_speed = 100,
            .min_speed = 0
        },
        .right_motor_config = {
            .type = MOTOR_TYPE_DC,
            .pin_pwm = right_pwm,
            .pin_dir1 = right_dir1,
            .pin_dir2 = right_dir2,
            .pin_enable = GPIO_NUM_NC,
            .pwm_config = {
                .timer_num = LEDC_TIMER_1,
                .channel = LEDC_CHANNEL_1,
                .frequency = 1000,
                .duty_resolution = LEDC_TIMER_10_BIT
            },
            .max_speed = 100,
            .min_speed = 0
        },
        .max_speed = 80,
        .min_speed = 10,
        .turn_speed_ratio = 60,
        .default_turn_mode = CAR_TURN_MODE_RADIUS,
        .acceleration_step = 5,
        .deceleration_step = 8,
        .ramp_delay_ms = 100
    };
    return config;
}

/* CMakeLists.txt 配置示例:

idf_component_register(SRCS "main.c" "motor.c" "car.c"
                      INCLUDE_DIRS "."
                      REQUIRES driver esp_timer freertos)

*/

/* 硬件连接示例 (L298N驱动板):

ESP32引脚  ->  L298N引脚  ->  功能
GPIO18    ->  ENA        ->  左电机PWM速度控制
GPIO19    ->  IN1        ->  左电机方向控制1
GPIO21    ->  IN2        ->  左电机方向控制2
GPIO22    ->  ENB        ->  右电机PWM速度控制  
GPIO23    ->  IN3        ->  右电机方向控制1
GPIO25    ->  IN4        ->  右电机方向控制2

L298N连接:
OUT1, OUT2 -> 左电机
OUT3, OUT4 -> 右电机
12V -> 电机电源正极
GND -> 电源负极和ESP32 GND
5V -> ESP32 5V (可选，为L298N逻辑供电)

*/