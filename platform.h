#ifndef __NANO_PLATFORM_H__
#define __NANO_PLATFORM_H__

#include "utils.h"

#ifdef __cplusplus
extern "C" {
#endif

// ===============================================================================
// 全局字符串常量
// ===============================================================================

#define NANO_VERSION "2604"

#define LOG_FILE_PATH "chat.jsonl"

// ===============================================================================
// 平台相关工具函数
// ===============================================================================

void sleep_in_ms(uint32_t ms);
uint64_t get_timestamp_in_ms();
int32_t graceful_shutdown();

// 将对话记录写入日志文件（JSONL格式）
int32_t write_chat_log(char *filepath, uint64_t timestamp, wchar_t* prompt, wchar_t* response);
// 读取文件，并返回新的wchar数组
wchar_t* read_file_to_wchar(char* filename);

// 根据设备类型选择不同的 m/calloc 实现
void *platform_calloc(size_t n, size_t sizeoftype);
void *platform_calloc_internal(size_t n, size_t sizeoftype);
void *platform_malloc(size_t nbytes);
void *platform_malloc_internal(size_t nbytes);

    // UI字符串缓冲区最大长度限制
    #define UI_STR_BUF_MAX_LENGTH (64)

    // I2C端口设备文件（屏幕、键盘、UPS共用）
    // #define I2C_DEVFILE "/dev/i2c-1"

    // GPIO设备文件
    // #define GPIO_CHIP_DEVFILE "/dev/gpiochip0"

    // SPI设备文件
    // #define SPI_DEVFILE "/dev/spidev0.0"

    // 模型目录
    #define MODEL_ROOT_DIR "/home/bd4sur/ai/_model/Nano"

    // 屏幕
    #define SSD1306
    #define OLED_I2C_ADDR (0x3c)
    #define SCREEN_WIDTH  (320)
    #define SCREEN_HEIGHT (240)

    // 键盘
    #define KB_I2C_ADDR (0x27)

    // 蜂鸣器
    // #define BUZZER_ENABLED
    #define BUZZER_GPIO 6

    // IMU
    #define IMU_ENABLED
    // #define IMU_DEVFILE "/dev/ttyAMA0"

    // UPS
    // #define UPS_ENABLED
    // #define UPS_I2C_ADDR (0x36)

    // ASR和TTS
    // #define ASR_ENABLED
    // #define TTS_ENABLED
    // #define ASR_SERVER_LOG_PATH "/home/bd4sur/ai/_model/FunASR/log.txt"

    // 是否使用pthread实现的matmul？（用于OpenWrt等对OpenMP不友好的场景）
    // #define MATMUL_PTHREAD

    // BadApple
    // #define BADAPPLE_ENABLED


#ifdef __cplusplus
}
#endif

#endif
