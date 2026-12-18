#include <stdint.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "driver/i2c_master.h"
#include "m5pm1.h"

// Pinos I2C
#define SDA GPIO_NUM_47
#define SCL GPIO_NUM_48

// Instância do M5PM1
static m5pm1_t pmic = {0};

void app_main(void) {

    // Configuração do barramento I2C
    i2c_master_bus_handle_t bus;

    i2c_master_bus_config_t cfg = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SDA,
        .scl_io_num = SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = 1
    };

    // Inicialização do I2C
    ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));

    // Inicialização do M5PM1
    ESP_ERROR_CHECK(m5pm1_init(&pmic, bus));

    // Leitura do registrador de identificação do M5PM1
    uint8_t id;
    ESP_ERROR_CHECK(m5pm1_get_id(&pmic, &id));
    printf("M5PM1 Device ID: 0x%02X\n", id);

    // Fontes de alimentação
    const char *fontes[] = {
        "5VIN",
        "5VINOUT",
        "BATERIA",
        "DESCONHECIDA"
    };

    while (1) {

        uint16_t mv;
        m5pm1_source_t fonte;

        // Leitura da tensão da bateria
        if (m5pm1_read_battery_mv(&pmic, &mv) == ESP_OK) {
            printf("Bateria: %u mV\n", (unsigned)mv);
        }

        // Identificação da fonte de alimentação
        if (m5pm1_get_power_source(&pmic, &fonte) == ESP_OK) {
            printf("Fonte: %s\n", fontes[fonte]);
        }

        printf("------------------------\n");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}