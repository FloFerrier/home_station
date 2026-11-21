add_library(itm STATIC)

target_sources(itm PRIVATE itm.c)

target_link_libraries(itm PRIVATE
    stm32_hal_driver
)

target_include_directories(itm PUBLIC .)
