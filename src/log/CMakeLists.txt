add_library(log STATIC)

target_sources(log PRIVATE log.c)

target_include_directories(log PUBLIC .)
