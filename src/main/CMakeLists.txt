idf_component_register(SRCS "ws2812.c" "main.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_uart esp_driver_gpio
                                     esp_driver_rmt esp_timer vfs
                                     ulp esp_hal_rtc_timer)

set(ulp_app_name ulp_${COMPONENT_NAME})
ulp_add_project(${ulp_app_name} "${CMAKE_CURRENT_LIST_DIR}/ulp/")