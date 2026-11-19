/* CrowPanel 7-inch ESP32-S3, RGB565 + GT911 (V2/V3).
 * Wiring reference: Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480.
 * Original ScopeBuddy: https://github.com/johannesboernsen/ScopeBuddy
 */
#include "scope_board.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_touch_gt911.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_rom_gpio.h"
#include "esp_rom_sys.h"
#include "esp_rom_uart.h"
#include "soc/gpio_sig_map.h"

static const char *TAG = "CROWPANEL7";
static const int rgb_pins[] = {15, 7, 6, 5, 4, 9, 46, 3, 8, 16, 1, 14, 21, 47, 48, 45};
static i2c_master_bus_handle_t touch_bus;
static esp_lcd_touch_handle_t touch;
static const char *startup_stage = "GPIO validation";

void scope_board_report_failure(const char *module, esp_err_t error)
{
    /* Normal operation reserves TXD0 for CH2. During failed initialization
     * no exercises run, so expose the cause through the USB-UART bridge. */
    gpio_set_direction(43, GPIO_MODE_OUTPUT);
    esp_rom_gpio_connect_out_signal(43, U0TXD_OUT_IDX, false, false);
    esp_rom_install_uart_printf();
    esp_rom_output_set_as_console(0);
    esp_rom_printf("ScopeBuddy init failed: %s / %s: %s\n",
                   module, startup_stage, esp_err_to_name(error));
}

static bool free_output_pin(int pin)
{
    if (!GPIO_IS_VALID_OUTPUT_GPIO(pin)) return false;
    /* RGB timing, backlight, touch I2C, flash/PSRAM, USB, boot straps,
     * and UART0 RX (driven by the USB-UART converter) are reserved.
     * UART0 TX can be a signal output only with the console disabled. */
    if (pin == 0 || pin == 2 || pin == 17 || pin == 18 || pin == 19 || pin == 20 ||
        (pin >= 22 && pin <= 37) || (pin >= 39 && pin <= 42) || pin == 44) return false;
#if !CONFIG_ESP_CONSOLE_NONE
    if (pin == 43) return false;
#endif
    for (size_t i = 0; i < sizeof(rgb_pins) / sizeof(rgb_pins[0]); ++i) {
        if (pin == rgb_pins[i]) return false;
    }
    return true;
}

static esp_err_t validate_outputs(void)
{
    int pins[] = {CONFIG_SCOPE_CH1_GPIO, CONFIG_SCOPE_CH2_GPIO,
#if CONFIG_SCOPE_ENCODER
                  CONFIG_SCOPE_ENCODER_CLK, CONFIG_SCOPE_ENCODER_DT, CONFIG_SCOPE_ENCODER_SW,
#endif
    };
    for (size_t i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        ESP_RETURN_ON_FALSE(free_output_pin(pins[i]), ESP_ERR_INVALID_ARG, TAG,
                            "GPIO%d conflicts with board hardware", pins[i]);
        for (size_t j = 0; j < i; ++j) {
            ESP_RETURN_ON_FALSE(pins[i] != pins[j], ESP_ERR_INVALID_ARG, TAG,
                                "GPIO%d assigned twice", pins[i]);
        }
    }
    const gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << CONFIG_SCOPE_CH1_GPIO) | (1ULL << CONFIG_SCOPE_CH2_GPIO),
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&cfg), TAG, "Output setup failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(CONFIG_SCOPE_CH1_GPIO, 0), TAG, "CH1 LOW failed");
    return gpio_set_level(CONFIG_SCOPE_CH2_GPIO, 0);
}

static esp_err_t init_touch(void)
{
    const i2c_master_bus_config_t bus = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = 19,
        .scl_io_num = 20,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus, &touch_bus), TAG, "Touch I2C failed");

    /* V3 adds a PCA9557 controlling GT911 reset/interrupt. V2 has none.
     * Probe it before touching any registers; preserve unrelated expander pins. */
    if (i2c_master_probe(touch_bus, 0x18, 100) == ESP_OK) {
        i2c_master_dev_handle_t expander;
        const i2c_device_config_t dev = {
            .dev_addr_length = I2C_ADDR_BIT_LEN_7,
            .device_address = 0x18,
            .scl_speed_hz = 100000,
        };
        ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(touch_bus, &dev, &expander), TAG, "PCA9557 add failed");
        uint8_t reg = 1, output;
        ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(expander, &reg, 1, &output, 1, 100), TAG, "PCA9557 read failed");
        reg = 3;
        uint8_t direction;
        ESP_RETURN_ON_ERROR(i2c_master_transmit_receive(expander, &reg, 1, &direction, 1, 100), TAG, "PCA9557 config read failed");
        uint8_t write[] = {1, output & ~3U};
        ESP_RETURN_ON_ERROR(i2c_master_transmit(expander, write, 2, 100), TAG, "PCA9557 reset latch failed");
        write[0] = 3;
        write[1] = direction & ~3U;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(expander, write, 2, 100), TAG, "PCA9557 outputs failed");
        vTaskDelay(pdMS_TO_TICKS(20));
        write[0] = 1;
        write[1] = (output & ~3U) | 1U;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(expander, write, 2, 100), TAG, "GT911 reset release failed");
        vTaskDelay(pdMS_TO_TICKS(100));
        write[0] = 3;
        write[1] = (direction & ~1U) | 2U;
        ESP_RETURN_ON_ERROR(i2c_master_transmit(expander, write, 2, 100), TAG, "GT911 interrupt input failed");
        ESP_RETURN_ON_ERROR(i2c_master_bus_rm_device(expander), TAG, "PCA9557 remove failed");
        ESP_LOGI(TAG, "V3 touch reset complete");
    }

    uint8_t address = 0x5d;
    if (i2c_master_probe(touch_bus, address, 100) != ESP_OK) address = 0x14;
    ESP_RETURN_ON_ERROR(i2c_master_probe(touch_bus, address, 100), TAG, "GT911 absent at 0x5d and 0x14");
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    io_cfg.dev_addr = address;
    io_cfg.scl_speed_hz = 400000;
    esp_lcd_panel_io_handle_t io;
    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(touch_bus, &io_cfg, &io), TAG, "Touch IO failed");
    const esp_lcd_touch_config_t cfg = {
        .x_max = 800,
        .y_max = 480,
        .rst_gpio_num = GPIO_NUM_NC,
        .int_gpio_num = GPIO_NUM_NC,
        .flags = {
#if CONFIG_SCOPE_TOUCH_MIRROR_X
            .mirror_x = true,
#endif
#if CONFIG_SCOPE_TOUCH_MIRROR_Y
            .mirror_y = true,
#endif
        },
    };
    return esp_lcd_touch_new_i2c_gt911(io, &cfg, &touch);
}

esp_err_t scope_board_init(void)
{
    ESP_RETURN_ON_ERROR(validate_outputs(), TAG, "Invalid signal/encoder pin assignment");
    ESP_RETURN_ON_ERROR(gpio_set_direction(2, GPIO_MODE_OUTPUT), TAG, "Backlight setup failed");
    ESP_RETURN_ON_ERROR(gpio_set_level(2, 0), TAG, "Backlight off failed");
    startup_stage = "GT911 touch";
    ESP_RETURN_ON_ERROR(init_touch(), TAG, "Touch initialization failed");
    startup_stage = "RGB panel";
    esp_lcd_panel_handle_t panel;
    esp_lcd_rgb_panel_config_t cfg = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = CONFIG_SCOPE_RGB_PCLK_HZ,
            .h_res = 800, .v_res = 480,
            .hsync_front_porch = 40, .hsync_pulse_width = 48, .hsync_back_porch = 40,
            .vsync_front_porch = 1, .vsync_pulse_width = 31, .vsync_back_porch = 13,
            .flags.pclk_active_neg = true,
        },
        .data_width = 16,
        .bits_per_pixel = 16,
        .num_fbs = 2,
        .bounce_buffer_size_px = 800 * 10,
        .hsync_gpio_num = 39, .vsync_gpio_num = 40,
        .de_gpio_num = 41, .pclk_gpio_num = 0, .disp_gpio_num = -1,
        .flags.fb_in_psram = true,
    };
    for (size_t i = 0; i < 16; ++i) cfg.data_gpio_nums[i] = rgb_pins[i];
    ESP_RETURN_ON_ERROR(esp_lcd_new_rgb_panel(&cfg, &panel), TAG, "RGB allocation failed (8MB octal PSRAM required)");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_reset(panel), TAG, "RGB reset failed");
    ESP_RETURN_ON_ERROR(esp_lcd_panel_init(panel), TAG, "RGB init failed");
    startup_stage = "LVGL task";
    lvgl_port_cfg_t lvgl = ESP_LVGL_PORT_INIT_CONFIG();
    lvgl.task_stack = 16384;
    ESP_RETURN_ON_ERROR(lvgl_port_init(&lvgl), TAG, "LVGL init failed");
    startup_stage = "LVGL RGB display";
    const lvgl_port_display_cfg_t display_cfg = {
        .panel_handle = panel,
        .buffer_size = 800 * 480,
        .double_buffer = true,
        .hres = 800, .vres = 480,
        .flags = {.buff_spiram = true, .direct_mode = true},
    };
    const lvgl_port_display_rgb_cfg_t rgb_cfg = {
        .flags = {.bb_mode = true, .avoid_tearing = true},
    };
    lv_disp_t *display = lvgl_port_add_disp_rgb(&display_cfg, &rgb_cfg);
    ESP_RETURN_ON_FALSE(display, ESP_ERR_NO_MEM, TAG, "LVGL display failed");
    startup_stage = "LVGL touch";
    const lvgl_port_touch_cfg_t touch_cfg = {.disp = display, .handle = touch};
    ESP_RETURN_ON_FALSE(lvgl_port_add_touch(&touch_cfg), ESP_ERR_NO_MEM, TAG, "LVGL touch failed");
    ESP_LOGI(TAG, "Ready: 800x480 RGB, GT911, CH1=GPIO%d, CH2=GPIO%d",
             CONFIG_SCOPE_CH1_GPIO, CONFIG_SCOPE_CH2_GPIO);
    return gpio_set_level(2, 1);
}
