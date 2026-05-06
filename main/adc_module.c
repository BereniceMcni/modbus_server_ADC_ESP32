#include "adc_module.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "ADC_MODULE";

static adc_oneshot_unit_handle_t s_adc2_handle = NULL;

static const adc_channel_t s_adc2_channels[6] = {
    ADC_CHANNEL_3,  // GPIO15
    ADC_CHANNEL_4,  // GPIO13
    ADC_CHANNEL_6,  // GPIO14
    ADC_CHANNEL_7,  // GPIO27
    ADC_CHANNEL_8,  // GPIO25
    ADC_CHANNEL_9,  // GPIO26
};

static uint16_t read_avg(adc_oneshot_unit_handle_t handle, adc_channel_t ch)
{
    int sum = 0, raw = 0;
    for (int i = 0; i < 10; i++) {
        adc_oneshot_read(handle, ch, &raw);
        sum += raw;
    }
    return (uint16_t)(sum / 10);
}

esp_err_t adc_module_init(void)
{
    adc_oneshot_chan_cfg_t ch_cfg = {
        .atten    = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };

    adc_oneshot_unit_init_cfg_t init1 = { .unit_id = ADC_UNIT_2 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init1, &s_adc2_handle));
    for (int i = 0; i < 6; i++) { 
        ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc2_handle,
                                                   s_adc2_channels[i],
                                                   &ch_cfg));
    }

    // // ADC2
    // adc_oneshot_unit_init_cfg_t init2 = { .unit_id = ADC_UNIT_2 };
    // ESP_ERROR_CHECK(adc_oneshot_new_unit(&init2, &s_adc2_handle));
    // ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc2_handle,
    //                                            ADC_CHANNEL_0,
    //                                            &ch_cfg));

    ESP_LOGI(TAG, "ADC inicializado (ADC2: CH4-CH9)");
    return ESP_OK;
}

esp_err_t adc_module_read_all(uint16_t out_values[6])  // ← CAMBIADO: 6 → 8
{
    int raw;

    // CH4-CH9 (igual que antes)
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_4);
    out_values[0] = (uint16_t)((raw * 50.0f / 4095.0f) * 100.0f);

    raw = read_avg(s_adc2_handle, ADC_CHANNEL_5);
    out_values[1] = (uint16_t)((raw * 50.0f / 4095.0f) * 100.0f);

    raw = read_avg(s_adc2_handle, ADC_CHANNEL_6);
    out_values[2] = (uint16_t)((raw * 30.0f / 4095.0f) * 100.0f);

    raw = read_avg(s_adc2_handle, ADC_CHANNEL_7);
    out_values[3] = (uint16_t)((50.0f + (raw * 10.0f / 4095.0f)) * 100.0f);

    raw = read_avg(s_adc2_handle, ADC_CHANNEL_8);
    out_values[4] = (uint16_t)((raw * 400.0f / 4095.0f) * 10.0f);

    raw = read_avg(s_adc2_handle, ADC_CHANNEL_9);
    out_values[5] = (uint16_t)((raw * 1200.0f / 4095.0f));


    return ESP_OK;
}