// #if defined(ARDUINO)
// #define WIFI_SSID     "SSID"
// #define WIFI_PASSWORD "PSWD"
// #define NTP_TIMEZONE  "UTC-8"
// #define NTP_SERVER1   "0.pool.ntp.org"
// #define NTP_SERVER2   "1.pool.ntp.org"
// #define NTP_SERVER3   "2.pool.ntp.org"
// #include <WiFi.h>

// // Different versions of the framework have different SNTP header file names and availability.
// #if __has_include(<esp_sntp.h>)
// #include <esp_sntp.h>
// #define SNTP_ENABLED 1
// #elif __has_include(<sntp.h>)
// #include <sntp.h>
// #define SNTP_ENABLED 1
// #endif

// #endif

// #ifndef SNTP_ENABLED
// #define SNTP_ENABLED 0
// #endif



#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>

#include "esp_task_wdt.h"
#include "esp_heap_caps.h"

#include <M5Unified.h>
#include <M5GFX.h>

#include "platform.h"
#include "flip.h"
#include "imu.h"
#include "graphics.h"
#include "ephemeris.h"
#include "nongli.h"

Nano_GFX *gfx;

static const int FLIP_RESOLUTION = 24;




// 模拟 timegm：struct tm (UTC) → time_t
time_t esp_timegm(struct tm *tm) {
    time_t t;
    char *tz = getenv("TZ");

    setenv("TZ", "UTC0", 1);
    tzset();
    t = mktime(tm);

    if (tz) setenv("TZ", tz, 1);
    else     unsetenv("TZ");
    tzset();

    return t;
}


static uint64_t linglong_first_call_timestamp = 0;
static uint32_t linglong_last_day = 0;
static uint32_t linglong_sunrise_time[2] = {0, 0}; // hour, minute
static uint32_t linglong_sunset_time[2] = {0, 0}; // hour, minute


void ui_app_linglong_draw_lite(
    int32_t x, int32_t y,
    int32_t year, int32_t month, int32_t day, int32_t hour, int32_t minute, int32_t second,
    double longitude, double latitude, double timezone
) {
    const uint8_t BG_R = 0, BG_G = 0, BG_B = 0;
    const uint8_t COORD_R = 66, COORD_G = 66, COORD_B = 66;
    const uint8_t NSWE_R = 255, NSWE_G = 0, NSWE_B = 0;
    const uint8_t DATETIME_R = 0, DATETIME_G = 255, DATETIME_B = 255;
    const uint8_t TEXT_R = 255, TEXT_G = 255, TEXT_B = 255;
    const uint8_t SUN_R = 255, SUN_G = 255, SUN_B = 0;
    const uint8_t MOON_R = 222, MOON_G = 222, MOON_B = 0;

    gfx_draw_rectangle(gfx, x, y, 128, 64, BG_R, BG_G, BG_B, 1);

    gfx_draw_circle(gfx, x+64, y+32, 30,         COORD_R, COORD_G, COORD_B, 1);
    gfx_draw_circle(gfx, x+64, y+32, 20,         COORD_R, COORD_G, COORD_B, 1);
    gfx_draw_circle(gfx, x+64, y+32, 10,         COORD_R, COORD_G, COORD_B, 1);
    gfx_draw_line(gfx,   x+32, y+32, x+96, y+32, COORD_R, COORD_G, COORD_B, 1);
    gfx_draw_line(gfx,   x+64, y+0, x+64, y+64,  COORD_R, COORD_G, COORD_B, 1);

    gfx_draw_rectangle(gfx, x+62-1, y+0,    5+2, 5+1, BG_R, BG_G, BG_B, 1); // N背景
    gfx_draw_rectangle(gfx, x+63-1, y+59-1, 3+2, 5+1, BG_R, BG_G, BG_B, 1); // S背景
    gfx_draw_rectangle(gfx, x+32-1, y+30-1, 5+2, 5+2, BG_R, BG_G, BG_B, 1); // W背景
    gfx_draw_rectangle(gfx, x+93-1, y+30-1, 3+2, 5+2, BG_R, BG_G, BG_B, 1); // E背景

    // 方位文字和周围的边框
    gfx_draw_textline_mini(gfx, L"N", x+62, y+0,  NSWE_R, NSWE_G, NSWE_B, 1); gfx_draw_point(gfx, x+61, y+2,  BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+67, y+2,  BG_R, BG_G, BG_B, 1);  gfx_draw_point(gfx, x+64, y+5, BG_R, BG_G, BG_B, 1);
    gfx_draw_textline_mini(gfx, L"S", x+63, y+59, NSWE_R, NSWE_G, NSWE_B, 1); gfx_draw_point(gfx, x+62, y+62, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+66, y+62, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+64, y+58, BG_R, BG_G, BG_B, 1);
    gfx_draw_textline_mini(gfx, L"W", x+32, y+30, NSWE_R, NSWE_G, NSWE_B, 1); gfx_draw_point(gfx, x+34, y+29, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+37, y+32, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+34, y+35, BG_R, BG_G, BG_B, 1);
    gfx_draw_textline_mini(gfx, L"E", x+93, y+30, NSWE_R, NSWE_G, NSWE_B, 1); gfx_draw_point(gfx, x+92, y+32, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+96, y+32, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+94, y+29, BG_R, BG_G, BG_B, 1); gfx_draw_point(gfx, x+94, y+35, BG_R, BG_G, BG_B, 1);

    gfx_draw_line(gfx, x+0, y+43, x+30, y+43, COORD_R, COORD_G, COORD_B, 1);

    wchar_t timestr[30];
    swprintf(timestr, 30, L"%04d-%02d-%02d\n%02d:%02d:%02d", year, month, day, hour, minute, second);
    gfx_draw_textline_mini(gfx, timestr, x+0, y+0, DATETIME_R, DATETIME_G, DATETIME_B, 1);

    double altitude_moon = 0.0;
    double azimuth_moon = 0.0;

    where_is_the_moon(year, month, day, hour, minute, second, timezone, longitude, latitude, &azimuth_moon, &altitude_moon);
    double i_deg = moon_phase(year, month, day, hour, minute, second, timezone);
    double moon_k = (1.0 + cos(i_deg / 180.0 * M_PI)) / 2.0;

    wchar_t coordstr_moon[30];
    swprintf(coordstr_moon, 30, L"MOON\nP:%d%%\nA:%.1f\nE:%.1f", (int32_t)(moon_k * 100.0), azimuth_moon, altitude_moon);
    gfx_draw_textline_mini(gfx, coordstr_moon, x+0, y+18, TEXT_R, TEXT_G, TEXT_B, 1);

    double x_moon = 64 + (90.0 - altitude_moon) * 32.0 / 90.0 * sin(azimuth_moon / 180.0 * M_PI);
    double y_moon = 32 - (90.0 - altitude_moon) * 32.0 / 90.0 * cos(azimuth_moon / 180.0 * M_PI);

    if (x_moon >= 32 && x_moon <= 96 && y_moon >= 0 && y_moon <= 64) {
        gfx_draw_point(gfx, x + (int)x_moon - 1, y + (int)y_moon - 1, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon - 1, y + (int)y_moon - 0, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon - 1, y + (int)y_moon + 1, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon - 0, y + (int)y_moon - 1, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon - 0, y + (int)y_moon - 0, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon - 0, y + (int)y_moon + 1, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon + 1, y + (int)y_moon - 1, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon + 1, y + (int)y_moon - 0, MOON_R, MOON_G, MOON_B, 1);
        gfx_draw_point(gfx, x + (int)x_moon + 1, y + (int)y_moon + 1, MOON_R, MOON_G, MOON_B, 1);
    }

    double altitude_sun = 0.0;
    double azimuth_sun = 0.0;

    where_is_the_sun(year, month, day, hour, minute, second, +8.0, longitude, latitude, &azimuth_sun, &altitude_sun);

    wchar_t coordstr_sun[30];
    swprintf(coordstr_sun, 30, L"SUN\nA:%.1f\nE:%.1f", azimuth_sun, altitude_sun);
    gfx_draw_textline_mini(gfx, coordstr_sun, x+0, y+46, TEXT_R, TEXT_G, TEXT_B, 1);

    double x_sun = 64 + (90.0 - altitude_sun) * 32.0 / 90.0 * sin(azimuth_sun / 180.0 * M_PI);
    double y_sun = 32 - (90.0 - altitude_sun) * 32.0 / 90.0 * cos(azimuth_sun / 180.0 * M_PI);

    if (x_sun >= 32 && x_sun <= 96 && y_sun >= 0 && y_sun <= 64) {
        gfx_draw_circle(gfx, x+(int)x_sun, y+(int)y_sun, 2, SUN_R, SUN_G, SUN_B, 1);
    }


    // 二分搜索日出日落时间
    if (linglong_first_call_timestamp == 0 || linglong_last_day != day) { // 只在首次调用和当天日期变化时计算
        int32_t sunrise_min = find_sunrise(year, month, day, timezone, longitude, latitude);
        if (sunrise_min != -1) {
            linglong_sunrise_time[0] = sunrise_min / 60;
            linglong_sunrise_time[1] = sunrise_min % 60;
        }
        int32_t sunset_min = find_sunset(year, month, day, timezone, longitude, latitude);
        if (sunset_min != -1) {
            linglong_sunset_time[0] = sunset_min / 60;
            linglong_sunset_time[1] = sunset_min % 60;
        }
    }
    wchar_t risefall_time[60];
    swprintf(risefall_time, 60, L"R:%02d:%02d\nS:%02d:%02d", linglong_sunrise_time[0], linglong_sunrise_time[1], linglong_sunset_time[0], linglong_sunset_time[1]);
    gfx_draw_textline_mini(gfx, risefall_time, x+98, y+0, TEXT_R, TEXT_G, TEXT_B, 1);

    gfx_draw_textline_mini(gfx, L"    BD4SUR\n 2011-2026", x+86, y+53, TEXT_R, TEXT_G, TEXT_B, 1);
}





void setup() {
    Serial.begin(115200);

    // esp_task_wdt_deinit();

    auto cfg = M5.config();
    M5.begin(cfg);

    //////////////////////////////////////////////////
    // 查看内存用量
    //////////////////////////////////////////////////

    Serial.println("AAA");

    Serial.printf("DRAM Free: %u bytes\n", 
                heap_caps_get_free_size(MALLOC_CAP_8BIT));  // DRAM 堆
    Serial.printf("Largest Block: %u bytes\n", 
                    heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
    Serial.printf("PSRAM Free: %u bytes\n", 
                    heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    Serial.printf("DMA-capable Free: %u bytes | Largest Block: %u bytes\n",
                    heap_caps_get_free_size(MALLOC_CAP_DMA),
                    heap_caps_get_largest_free_block(MALLOC_CAP_DMA));


    //////////////////////////////////////////////////
    // 设置GFX
    //////////////////////////////////////////////////

    gfx = (Nano_GFX*)platform_calloc(1, sizeof(Nano_GFX));
    gfx_init(gfx, SCREEN_WIDTH, SCREEN_HEIGHT, GFX_COLOR_MODE_RGB565);

    // 分配帧缓冲区（双缓冲，适配DMA最大连续块）
    uint32_t half_height = SCREEN_HEIGHT / 2;
    uint32_t half_pixels = SCREEN_WIDTH * half_height;
    gfx->frame_buffer_rgb565_top = (uint16_t *)heap_caps_malloc(
        half_pixels * sizeof(uint16_t), MALLOC_CAP_DMA);
    gfx->frame_buffer_rgb565_bottom = (uint16_t *)heap_caps_malloc(
        half_pixels * sizeof(uint16_t), MALLOC_CAP_DMA);

    if (!gfx->frame_buffer_rgb565_top || !gfx->frame_buffer_rgb565_bottom) {
        Serial.println("Failed to alloc frame buffers!");
        while (1) delay(1000);
    }

    memset(gfx->frame_buffer_rgb565_top, 0, SCREEN_WIDTH * (SCREEN_HEIGHT / 2) * sizeof(uint16_t));
    memset(gfx->frame_buffer_rgb565_bottom, 0, SCREEN_WIDTH * (SCREEN_HEIGHT / 2) * sizeof(uint16_t));










//     WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
//     while (WiFi.status() != WL_CONNECTED) {
//         Serial.print('.');
//         delay(500);
//     }
//     Serial.println("\r\n WiFi Connected.");

//     configTzTime(NTP_TIMEZONE, NTP_SERVER1, NTP_SERVER2, NTP_SERVER3);

// #if SNTP_ENABLED
//     while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
//         Serial.print('.');
//         delay(1000);
//     }
// #else
//     delay(1600);
//     struct tm timeInfo;
//     while (!getLocalTime(&timeInfo, 1000)) {
//         Serial.print('.');
//     };
// #endif

//     Serial.println("\r\n NTP Connected.");

//     time_t t = time(nullptr) + 1;  // Advance one second.
//     while (t > time(nullptr));     // Synchronization in seconds
//     M5.Rtc.setDateTime(gmtime(&t));




    M5.Speaker.setVolume(10);





    float k = (float)(gfx->width) / (float)(gfx->height);
    flip_init(k, 1.0f, FLIP_RESOLUTION, 1);

    M5.BtnA.setDebounceThresh(30);
    M5.BtnB.setDebounceThresh(30);
    M5.BtnC.setDebounceThresh(30);

    Serial.println("Setup done");
}


static int hourglass_config_count = 0;
static int show_particles = 1;
static int show_grid = 1;
static float damping_coeff = 1e20f;

static int lcd_brightness = 255;

#define UI_STATE_DEFAULT   (0)
#define UI_STATE_HOURGLASS (1)
#define UI_STATE_EPH       (2)

static int UI_STATE = UI_STATE_HOURGLASS;

void loop() {
    static unsigned long frame_count = 0;
    static unsigned long last_time = millis();
    static int fps = 0;

    frame_count++;
    unsigned long now = millis();
    if (now - last_time >= 1000) {
        fps = (int)frame_count;
        frame_count = 0;
        last_time = now;
    }

    M5.update();

    if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || M5.BtnC.wasPressed()) {
        M5.Speaker.tone(7000, 50);  // frequency, duration
        if (M5.BtnA.wasPressed()) {
            if (UI_STATE == UI_STATE_HOURGLASS) {
                UI_STATE = UI_STATE_EPH;
            }
            else {
                UI_STATE = UI_STATE_HOURGLASS;
            }
        }
        else if (M5.BtnB.wasPressed()) {
            if (hourglass_config_count == 0) {
                show_grid = 0;
                show_particles = 1;
            }
            else if (hourglass_config_count == 1) {
                show_grid = 1;
                show_particles = 0;
            }
            else if (hourglass_config_count == 2) {
                show_grid = 1;
                show_particles = 1;
            }
            hourglass_config_count++;
            hourglass_config_count = hourglass_config_count % 3;
        }
        else if (M5.BtnC.wasPressed()) {
            if (UI_STATE == UI_STATE_HOURGLASS) {
                if (damping_coeff > 0.1f) { // 避免直接比0
                    damping_coeff = 0.0f;
                }
                else {
                    damping_coeff = 1e20f;
                }
            }
            else if (UI_STATE == UI_STATE_EPH) {
                lcd_brightness += 32;
                lcd_brightness = lcd_brightness % 256;
                M5.Display.setBrightness(lcd_brightness);
            }

        }
        // M5.Power.setVibration(240);
        // delay(100);
        // M5.Power.setVibration(0);
    }

    // 读取RTC，再转成BJT
    auto dt = M5.Rtc.getDateTime();
    struct tm utc = {0};

    utc.tm_year  = dt.date.year - 1900;      // struct tm 年份从 1900 算起
    utc.tm_mon   = dt.date.month - 1;        // 月份 0-11
    utc.tm_mday  = dt.date.date;             // 日 1-31
    utc.tm_hour  = dt.time.hours;
    utc.tm_min   = dt.time.minutes;
    utc.tm_sec   = dt.time.seconds;
    utc.tm_isdst = -1;                       // 不启用夏令时判断
    time_t ts = esp_timegm(&utc);
    ts += 8 * 3600;
    struct tm bj;
    gmtime_r(&ts, &bj);
    int year   = bj.tm_year + 1900;
    int month  = bj.tm_mon + 1;
    int day    = bj.tm_mday;
    int hour   = bj.tm_hour;
    int minute = bj.tm_min;
    int second = bj.tm_sec;


    // 获取重力方向
    float gravity_x = 0.0f;
    float gravity_y = 0.0f;

    float gx = 0.0f;
    float gy = 0.0f;
    float gz = 0.0f;

    int ret = -1;
    int32_t imu_count = 3000;
    do {
        ret = imu_read_angle(&gx, &gy, &gz);

        imu_count--;
        if (imu_count <= 0) {
            printf("IMU读取超时，重置\n");
            imu_reset();
            break;
        }
    } while(ret != 0);

    gravity_x = -9.8f * gx;
    gravity_y = -9.8f * gy;

    // printf("gx=%-10.2f    gy=%-10.2f\n", gravity_x, gravity_y);


    gfx_soft_clear(gfx);

    if (UI_STATE == UI_STATE_HOURGLASS) {

        float k = (float)(gfx->width) / (float)(gfx->height);

        render_flip(
            gfx, 0, 0, gfx->width, gfx->height,
            k, 1.0f, FLIP_RESOLUTION,     /* pool_width, pool_height, resolution */
            gravity_x, gravity_y,    /* gravity_x, gravity_y */
            1.6f / 60.0f,    /* dt */
            0.8f,            /* flip_ratio */
            20, 2,           /* num_pressure_iters, num_particle_iters */
            1.0f,            /* over_relaxation */
            1, 1,            /* compensate_drift, separate_particles */
            show_particles, show_grid,
            damping_coeff, 1.0f
        );
    }

    else if (UI_STATE == UI_STATE_EPH) {
        ui_app_linglong_draw_lite(
            (gfx->width - 128) / 2, (gfx->height - 64) / 2,
            year, month, day, hour, minute, second,
            119.0, 32.0, 8.0
        );

        wchar_t nongli_wcs_buffer[33];
        LunarDate *nongli = lunar_calculate(year, month, day, hour, minute, second, 8.0);
        _mbstowcs(nongli_wcs_buffer, nongli->full_display, 33);
        gfx_draw_textline_centered(gfx, nongli_wcs_buffer, gfx->width / 2, gfx->height - 13 * 2 + 6, 255, 180, 52, 1);
    }

    // 所有状态共用的UI行为

    bool isCharging = M5.Power.isCharging();
    // Set LED based on charging status
    if (isCharging) {
        M5.Power.setLed(255); // Set LED to light when charging
    } else {
        M5.Power.setLed(0);
    }
    int vol_per = M5.Power.getBatteryLevel();
    int vol = M5.Power.getBatteryVoltage();
    int cur = M5.Power.getBatteryCurrent();

    wchar_t info_buf[100];
    swprintf(info_buf, 100, L"电量:%d%%  |  %dmV  |  %dmA%ls", vol_per, vol, cur, (isCharging ? L"  |  正在充电" : L""));
    gfx_draw_textline_centered(gfx, info_buf, gfx->width/2, 6 + 13*0, 255, 255, 255, 1);

    swprintf(info_buf, 100, L"%04d-%02d-%02d %02d:%02d:%02d | %dFPS | %ls", year, month, day, hour, minute, second, fps, ((damping_coeff > 0.1f) ? L"节流开启" : L"节流关闭"));
    gfx_draw_textline_centered(gfx, info_buf, gfx->width/2, gfx->height - 7, 255, 255, 255, 1);




    gfx_refresh(gfx);

}