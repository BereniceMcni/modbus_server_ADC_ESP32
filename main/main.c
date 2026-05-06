#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "adc_module.h"
#include "modbus_slave.h"

static const char *TAG = "MAIN";

#define SAMPLE_PERIOD_MS  9000
#define NUM_ADC_CHANNELS 6

void app_main(void)
{
    ESP_ERROR_CHECK(adc_module_init());
    ESP_ERROR_CHECK(modbus_slave_init());

    ESP_LOGI(TAG, "Sistema listo. Leyendo %d canales ADC cada %d ms.", 
             NUM_ADC_CHANNELS, SAMPLE_PERIOD_MS);

    uint16_t adc_values[NUM_ADC_CHANNELS]; 
    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (1) {
        adc_module_read_all(adc_values);
        modbus_slave_update_registers(adc_values);

        // Log ampliado
        ESP_LOGI(TAG, "ADC → HR | [0]=%u [1]=%u [2]=%u [3]=%u [4]=%u [5]=%u",
                 adc_values[0], adc_values[1], adc_values[2], adc_values[3],
                 adc_values[4], adc_values[5]);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
    }
}