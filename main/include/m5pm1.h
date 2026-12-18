#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

#define M5PM1_ADDR 0x6E

// Inicialize com {0}. Use uma instância por dispositivo.
typedef struct {
    i2c_master_dev_handle_t handle;
} m5pm1_t;

typedef enum {
    M5PM1_5VIN = 0,
    M5PM1_5VINOUT = 1,
    M5PM1_BATTERY = 2,
    M5PM1_UNKNOWN = 3
} m5pm1_source_t;

// O barramento pertence à aplicação. Estas funções não criam nem apagam o bus.
esp_err_t m5pm1_init(m5pm1_t *dev, i2c_master_bus_handle_t bus);
esp_err_t m5pm1_deinit(m5pm1_t *dev);
esp_err_t m5pm1_get_id(const m5pm1_t *dev, uint8_t *id);
esp_err_t m5pm1_read_battery_mv(const m5pm1_t *dev, uint16_t *mv);
esp_err_t m5pm1_get_power_source(const m5pm1_t *dev, m5pm1_source_t *source);
esp_err_t m5pm1_set_ldo(const m5pm1_t *dev, bool on);
// Específico do StickS3 com PYG2 ativo em nível alto. Afeta também o áudio.
esp_err_t m5pm1_set_l3b(const m5pm1_t *dev, bool on);

#ifdef __cplusplus
}
#endif

