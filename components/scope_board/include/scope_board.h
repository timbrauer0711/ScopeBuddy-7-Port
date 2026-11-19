#pragma once

#include "sdkconfig.h"
#include "esp_err.h"

#define SCOPE_STRING_INNER(x) #x
#define SCOPE_STRING(x) SCOPE_STRING_INNER(x)
#define SCOPE_CH1_NAME "GPIO" SCOPE_STRING(CONFIG_SCOPE_CH1_GPIO)
#define SCOPE_CH2_NAME "GPIO" SCOPE_STRING(CONFIG_SCOPE_CH2_GPIO)
#if CONFIG_SCOPE_ENCODER
#define SCOPE_ENCODER_CLK_NAME "GPIO" SCOPE_STRING(CONFIG_SCOPE_ENCODER_CLK)
#define SCOPE_ENCODER_DT_NAME "GPIO" SCOPE_STRING(CONFIG_SCOPE_ENCODER_DT)
#define SCOPE_ENCODER_SW_NAME "GPIO" SCOPE_STRING(CONFIG_SCOPE_ENCODER_SW)
#else
#define SCOPE_ENCODER_CLK_NAME "aus"
#define SCOPE_ENCODER_DT_NAME "aus"
#define SCOPE_ENCODER_SW_NAME "aus"
#endif
#if CONFIG_IDF_TARGET_ESP32S3
#define SCOPE_APP_NAME "ScopeBuddy 7 Port"
#define SCOPE_VERSION "0.5.1-7port.1"
#else
#define SCOPE_APP_NAME "ScopeBuddy"
#define SCOPE_VERSION "0.5.1"
#endif

#if CONFIG_IDF_TARGET_ESP32P4
#include "bsp_display.h"
#include "bsp_illuminate.h"
#include "bsp_i2c.h"
#include "bsp_stc8h1kxx.h"
#else
esp_err_t scope_board_init(void);
void scope_board_report_failure(const char *module, esp_err_t error);
#endif
