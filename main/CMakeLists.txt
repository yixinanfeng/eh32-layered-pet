idf_component_register(SRCS "eh.c" "demo.c" "board.c" INCLUDE_DIRS "."
                       REQUIRES esp_lcd esp_timer esp_psram esp_system)
target_compile_options(${COMPONENT_LIB} PRIVATE -O3)
if(CONFIG_EH32_CORE)
    target_sources(${COMPONENT_LIB} PRIVATE "core.c")
endif()
