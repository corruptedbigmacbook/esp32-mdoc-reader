idf_component_register(
    SRCS "FreeRTOS_CLI.c"
    INCLUDE_DIRS "include"
    REQUIRES freertos
)

target_compile_definitions(
    ${COMPONENT_LIB}
    PRIVATE configCOMMAND_INT_MAX_OUTPUT_SIZE=256
)
