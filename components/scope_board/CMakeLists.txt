if(IDF_TARGET STREQUAL "esp32p4")
    idf_component_register(INCLUDE_DIRS "include"
        REQUIRES bsp_display bsp_illuminate bsp_i2c bsp_stc8h1kxx)
elseif(IDF_TARGET STREQUAL "esp32s3")
    idf_component_register(SRCS "crowpanel7.c" INCLUDE_DIRS "include"
        REQUIRES esp_lcd esp_lvgl_port esp_lcd_touch_gt911 esp_driver_i2c driver)
else()
    message(FATAL_ERROR "Supported boards: CrowPanel 5-inch P4 and CrowPanel 7-inch ESP32-S3. Other CYDs need their own display backend.")
endif()
