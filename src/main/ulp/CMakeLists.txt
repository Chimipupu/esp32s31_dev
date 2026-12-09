cmake_minimum_required(VERSION 3.22)

project(${ULP_APP_NAME})
add_executable(${ULP_APP_NAME} main.c)

include(IDFULPProject)
ulp_apply_default_options(${ULP_APP_NAME})
ulp_apply_default_sources(${ULP_APP_NAME})
ulp_add_build_binary_targets(${ULP_APP_NAME})

set(ULP_EXTRA_COMPONENTS
    esp_driver_uart
    esp_driver_i2c
    esp_driver_spi
    esp_driver_gpio
    esp_hal_rtc_timer
    esp_hal_uart
    esp_hal_i2c
    esp_hal_gpspi
    esp_hal_gpio
    esp_hal_pmu
    esp_hal_clock
    esp_hal_ana_conv
    esp_hal_touch_sens
)

foreach(comp IN LISTS ULP_EXTRA_COMPONENTS)
    if(EXISTS "${IDF_PATH}/components/${comp}/include")
        target_include_directories(${ULP_APP_NAME} PRIVATE "${IDF_PATH}/components/${comp}/include")
    endif()
    if(EXISTS "${IDF_PATH}/components/${comp}/${IDF_TARGET}/include")
        target_include_directories(${ULP_APP_NAME} PRIVATE "${IDF_PATH}/components/${comp}/${IDF_TARGET}/include")
    endif()
endforeach()