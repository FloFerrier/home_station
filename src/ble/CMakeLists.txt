add_library(ble STATIC)

target_sources(ble PRIVATE
    ble.c
    bthome.c
    rn4871.c
)

target_link_libraries(ble PRIVATE
    freertos_kernel
    log
    stm32_hal_driver
)

target_include_directories(ble PUBLIC .)