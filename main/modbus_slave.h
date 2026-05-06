#pragma once
#include <stdint.h>
#include "esp_err.h"

// Inicializa el esclavo Modbus RTU.
// ADC: offsets 69-74 (solo lectura). LED/GPIO5: offset 95 (lectura/escritura).
esp_err_t modbus_slave_init(void);

// Escribe los 6 valores ADC en los Holding Registers (thread-safe).
esp_err_t modbus_slave_update_registers(const uint16_t values[6]);
