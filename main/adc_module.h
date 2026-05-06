#pragma once
#include <stdint.h>
#include "esp_err.h"

// Cambiar de 6 a 8 canales
#define NUM_ADC_CHANNELS 6

/**
 * @brief Inicializa ADC1 (canales 0-7) y ADC2 (canales 0-1).
 */
esp_err_t adc_module_init(void);

/**
 * @brief Lee los 8 canales ADC con promedio de 10 muestras.
 */
esp_err_t adc_module_read_all(uint16_t out_values[6]);