add_library(fsm STATIC)

target_sources(fsm PRIVATE fsm.c)

target_link_libraries(fsm PRIVATE
    ble
    freertos_kernel
    led
    log
    sampling
    shell
    stm32_hal_driver
)

target_include_directories(fsm PUBLIC .)