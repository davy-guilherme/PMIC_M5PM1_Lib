#include "m5pm1.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define REG_ID        0x00
#define REG_PWR_SRC   0x04
#define REG_PWR_CFG   0x06
#define REG_GPIO_MODE 0x10
#define REG_GPIO_OUT  0x11
#define REG_GPIO_DRV  0x13
#define REG_GPIO_FUNC 0x16
#define REG_VBAT_L    0x22

#define LDO_EN    (1u << 2)
#define PYG2      (1u << 2)
#define PYG2_FUNC (3u << 4)
#define TIMEOUT_MS 100

static esp_err_t ler(const m5pm1_t *dev, uint8_t reg, uint8_t *dados, size_t n)
{
    if (!dev || !dados || !n) return ESP_ERR_INVALID_ARG;
    if (!dev->handle) return ESP_ERR_INVALID_STATE;

    // A primeira tentativa pode acordar o M5PM1.
    esp_err_t erro;
    for (int i = 0; i < 3; i++) {
        erro = i2c_master_transmit_receive(dev->handle, &reg, 1, dados, n, TIMEOUT_MS);
        if (erro == ESP_OK) break;
        if (i < 2) vTaskDelay(pdMS_TO_TICKS(50) + 1);
    }
    return erro;
}

// Preserva os bits dos demais periféricos e verifica os bits alterados.
static esp_err_t alterar_reg(const m5pm1_t *dev, uint8_t reg, uint8_t mascara, uint8_t valor)
{
    uint8_t atual;
    esp_err_t erro = ler(dev, reg, &atual, 1);
    if (erro != ESP_OK) return erro;

    uint8_t novo = (atual & ~mascara) | (valor & mascara);
    if (novo == atual) return ESP_OK;
    uint8_t dados[] = {reg, novo};
    erro = i2c_master_transmit(dev->handle, dados, sizeof dados, TIMEOUT_MS);
    if (erro != ESP_OK) return erro;

    erro = ler(dev, reg, &atual, 1);
    if (erro != ESP_OK) return erro;
    return ((atual ^ novo) & mascara) ? ESP_FAIL : ESP_OK;
}

esp_err_t m5pm1_init(m5pm1_t *dev, i2c_master_bus_handle_t bus)
{
    if (!dev || !bus) return ESP_ERR_INVALID_ARG;
    if (dev->handle) return ESP_ERR_INVALID_STATE;
    i2c_device_config_t cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = M5PM1_ADDR,
        .scl_speed_hz = 100000
    };
    esp_err_t erro = i2c_master_bus_add_device(bus, &cfg, &dev->handle);
    if (erro != ESP_OK) return erro;
    uint8_t id;
    erro = m5pm1_get_id(dev, &id);
    if (erro != ESP_OK) m5pm1_deinit(dev);
    return erro;
}

esp_err_t m5pm1_deinit(m5pm1_t *dev)
{
    if (!dev) return ESP_ERR_INVALID_ARG;
    if (!dev->handle) return ESP_ERR_INVALID_STATE;
    esp_err_t erro = i2c_master_bus_rm_device(dev->handle);
    if (erro == ESP_OK) dev->handle = NULL;
    return erro;
}

esp_err_t m5pm1_get_id(const m5pm1_t *dev, uint8_t *id)
{
    return ler(dev, REG_ID, id, 1);
}

esp_err_t m5pm1_read_battery_mv(const m5pm1_t *dev, uint16_t *mv)
{
    if (!mv) return ESP_ERR_INVALID_ARG;
    uint8_t dados[2];
    esp_err_t erro = ler(dev, REG_VBAT_L, dados, 2);
    if (erro == ESP_OK) *mv = dados[0] | ((uint16_t)dados[1] << 8);
    return erro;
}

esp_err_t m5pm1_get_power_source (const m5pm1_t *dev, m5pm1_source_t *source) {
    
    if (!source) return ESP_ERR_INVALID_ARG;

    uint8_t valor;

    esp_err_t erro = ler(dev, REG_PWR_SRC, &valor, 1);

    if (erro != ESP_OK) return erro;

    if (valor & 0x01)
        *source = M5PM1_5VIN;

    else if (valor & 0x02)
        *source = M5PM1_5VINOUT;

    else if (valor & 0x04)
        *source = M5PM1_BATTERY;

    else
        *source = M5PM1_UNKNOWN;

    return ESP_OK;
}

esp_err_t m5pm1_set_ldo(const m5pm1_t *dev, bool on)
{
    return alterar_reg(dev, REG_PWR_CFG, LDO_EN, on ? LDO_EN : 0);
}

esp_err_t m5pm1_set_l3b(const m5pm1_t *dev, bool on)
{
    
    esp_err_t erro = alterar_reg(dev, REG_GPIO_FUNC, PYG2_FUNC, 0);
    if (erro != ESP_OK) return erro;
    erro = alterar_reg(dev, REG_GPIO_MODE, PYG2, PYG2);
    if (erro != ESP_OK) return erro;
    erro = alterar_reg(dev, REG_GPIO_DRV, PYG2, 0);
    if (erro != ESP_OK) return erro;
    erro = alterar_reg(dev, REG_GPIO_OUT, PYG2, on ? PYG2 : 0);
    if (erro == ESP_OK && on) vTaskDelay(pdMS_TO_TICKS(20) + 1);
    return erro;
}

