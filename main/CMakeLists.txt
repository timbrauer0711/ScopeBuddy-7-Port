set(sources main.c scopebuddy_lessons.c scopebuddy_output.c encoder_input.c)
file(GLOB ui_sources "ui/*.c")
idf_component_register(SRCS ${sources} ${ui_sources}
    INCLUDE_DIRS "include" "ui"
    REQUIRES driver bsp_extra scope_board esp_timer esp_app_format nvs_flash)
