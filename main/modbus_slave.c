#include "modbus_slave.h"
#include "mbcontroller.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "MB_SLAVE";

#define MB_PORT_NUM     UART_NUM_1
#define MB_SLAVE_ADDR   10
#define MB_BAUD_RATE    9600
#define MB_UART_TXD     17
#define MB_UART_RXD     16
#define MB_UART_RTS     4
#define GPIO_CTRL_PIN   5

// Holding register offsets (PDU 0-indexed, FC06 address = offset value)
// Master debe escribir a dirección 0x005F (95 decimal) → registro 40096 en notación 40001
#define ADC_OFFSET  69   // offsets 69-74: canales ADC (solo lectura por maestro)
#define LED_OFFSET  95   // offset 95:    control GPIO5

static uint16_t s_adc_regs[6] = {0};
static uint16_t s_led_reg      = 0;
static void    *s_mb_handle    = NULL;

static void modbus_event_task(void *pvParameters)
{
    void *handle = pvParameters;
    uint16_t last_led = 0;

    while (1) {
        // Suscribirse a RD y WR para evitar que la queue de notificaciones se llene
        // con eventos RD no consumidos (que bloquearían el procesamiento de eventos WR).
        mbc_slave_check_event(handle, MB_EVENT_HOLDING_REG_WR | MB_EVENT_HOLDING_REG_RD);

        // Vaciar TODOS los ítems pendientes en la queue. Si sólo se lee uno por ciclo,
        // un ítem RD al frente puede dejar huérfano al ítem WR del LED.
        mb_param_info_t info;
        bool led_written = false;
        while (mbc_slave_get_param_info(handle, &info, 0) == ESP_OK) {
            if ((info.type & MB_EVENT_HOLDING_REG_WR) && (info.mb_offset == LED_OFFSET)) {
                led_written = true;
            }
        }

        if (!led_written) continue;

        mbc_slave_lock(handle);
        uint16_t val = s_led_reg;
        mbc_slave_unlock(handle);

        if (val != last_led) {
            last_led = val;
            gpio_set_level(GPIO_CTRL_PIN, val ? 1 : 0);
            ESP_LOGI(TAG, "GPIO%d → %s (val=%u)", GPIO_CTRL_PIN, val ? "HIGH" : "LOW", val);
        }
    }
}

esp_err_t modbus_slave_init(void)
{
    gpio_config_t gpio_cfg = {
        .pin_bit_mask = 1ULL << GPIO_CTRL_PIN,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&gpio_cfg));
    gpio_set_level(GPIO_CTRL_PIN, 0);

    mb_communication_info_t comm = {
        .ser_opts.port      = MB_PORT_NUM,
        .ser_opts.mode      = MB_RTU,
        .ser_opts.baudrate  = MB_BAUD_RATE,
        .ser_opts.parity    = MB_PARITY_NONE,
        .ser_opts.data_bits = UART_DATA_8_BITS,
        .ser_opts.stop_bits = UART_STOP_BITS_1,
        .ser_opts.uid       = MB_SLAVE_ADDR,
    };
    ESP_ERROR_CHECK(mbc_slave_create_serial(&comm, &s_mb_handle));

    mb_register_area_descriptor_t area;

    area = (mb_register_area_descriptor_t){
        .type         = MB_PARAM_HOLDING,
        .start_offset = ADC_OFFSET,
        .address      = s_adc_regs,
        .size         = sizeof(s_adc_regs),
        .access       = MB_ACCESS_RO,
    };
    ESP_ERROR_CHECK(mbc_slave_set_descriptor(s_mb_handle, area));

    area = (mb_register_area_descriptor_t){
        .type         = MB_PARAM_HOLDING,
        .start_offset = LED_OFFSET,
        .address      = &s_led_reg,
        .size         = sizeof(s_led_reg),
        .access       = MB_ACCESS_RW,
    };
    ESP_ERROR_CHECK(mbc_slave_set_descriptor(s_mb_handle, area));
    ESP_ERROR_CHECK(mbc_slave_start(s_mb_handle));

    ESP_ERROR_CHECK(uart_set_pin(MB_PORT_NUM, MB_UART_TXD, MB_UART_RXD,
                                 MB_UART_RTS, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_set_mode(MB_PORT_NUM, UART_MODE_RS485_HALF_DUPLEX));

    xTaskCreate(modbus_event_task, "mb_event", 4096, s_mb_handle, 5, NULL);

    ESP_LOGI(TAG, "Modbus RTU esclavo | addr=%d | ADC: regs %d-%d | LED: reg %d (dir FC06: 0x%04X)",
             MB_SLAVE_ADDR, ADC_OFFSET, ADC_OFFSET + 5, LED_OFFSET, LED_OFFSET);
    return ESP_OK;
}

esp_err_t modbus_slave_update_registers(const uint16_t values[6])
{
    mbc_slave_lock(s_mb_handle);
    memcpy(s_adc_regs, values, sizeof(s_adc_regs));
    mbc_slave_unlock(s_mb_handle);
    return ESP_OK;
}     
