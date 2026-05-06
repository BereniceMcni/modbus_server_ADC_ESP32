idf_component_register(
    SRCS "modbus_slave.c" "adc_module.c" "main.c" 
    INCLUDE_DIRS "."
    REQUIRES driver esp_adc esp-modbus
)