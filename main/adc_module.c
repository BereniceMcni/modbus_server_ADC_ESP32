#include "adc_module.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

static const char *TAG = "ADC_MODULE";

static adc_oneshot_unit_handle_t s_adc2_handle = NULL;
static adc_cali_handle_t      adc2_cali_handle = NULL;

static const adc_channel_t s_adc2_channels[6] = {
    ADC_CHANNEL_3,  // GPIO15 Pmeas
    ADC_CHANNEL_4,  // GPIO13 Qmeas
    ADC_CHANNEL_6,  // GPIO14 Vgrid
    ADC_CHANNEL_7,  // GPIO27 Fmeas
    ADC_CHANNEL_8,  // GPIO25 Ppv(Available power from PV)
    ADC_CHANNEL_9,  // GPIO26 Irradiance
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
        .bitwidth = ADC_BITWIDTH_12,
    };

    adc_oneshot_unit_init_cfg_t init1 = { .unit_id = ADC_UNIT_2 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init1, &s_adc2_handle));
    for (int i = 0; i < 6; i++) { 
        ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc2_handle,
                                                   s_adc2_channels[i],
                                                   &ch_cfg));
    }

    adc_cali_line_fitting_config_t cali_config = {
    .unit_id = ADC_UNIT_2,
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_12,
    };

    ESP_ERROR_CHECK(
        adc_cali_create_scheme_line_fitting(
            &cali_config,
            &adc2_cali_handle
        )
    );

    ESP_LOGI(TAG, "ADC inicializado (ADC2: CH4-CH9)");
    return ESP_OK;
}

esp_err_t adc_module_read_all(uint16_t out_values[6])
{
    int raw;

    int voltage_mv = 0;

    // =========================
    // Pmeas
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_3);

    adc_cali_raw_to_voltage(
        adc2_cali_handle,
        raw,
        &voltage_mv
    );

    out_values[0] = (uint16_t)(((voltage_mv / 2450.0f) * 50.0f) * 100.0f);


    // =========================
    // Qmeas
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_4);

    adc_cali_raw_to_voltage(
        adc2_cali_handle,
        raw,
        &voltage_mv
    );

    out_values[1] = (uint16_t)(((voltage_mv / 2450.0f) * 50.0f) * 100.0f);


    // =========================
    // Vgrid
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_6);

    adc_cali_raw_to_voltage(adc2_cali_handle, raw, &voltage_mv);

    out_values[2] = (uint16_t)(((voltage_mv / 2450.0f) * 27.6f) * 100.0f);


    // =========================
    // Fmeas
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_7);

    adc_cali_raw_to_voltage(
        adc2_cali_handle,
        raw,
        &voltage_mv
    );

    out_values[3] = (uint16_t)(((voltage_mv / 2450.0f) * 75.0f) * 100.0f);


    // =========================
    // Ppv
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_8);

    adc_cali_raw_to_voltage(
        adc2_cali_handle,
        raw,
        &voltage_mv
    );

    out_values[4] = (uint16_t)(((voltage_mv / 2450.0f) * 450.0f) * 100.0f);


    // =========================
    // Irradiance
    // =========================
    raw = read_avg(s_adc2_handle, ADC_CHANNEL_9);

    adc_cali_raw_to_voltage(
        adc2_cali_handle,
        raw,
        &voltage_mv
    );

    out_values[5] = (uint16_t)(((voltage_mv / 2450.0f) * 1200.0f) * 100.0f);
        return ESP_OK;
}