# M5Stack_M5PM1_Lib

Biblioteca independente em C para controlar o gerenciador de energia M5PM1 pelo I²C do ESP-IDF. Permite ler a tensão da bateria, identificar as fontes de alimentação disponíveis e controlar o regulador LDO e a alimentação L3B do StickS3.

O exemplo usa apenas o monitor serial. A aplicação cria o barramento I²C e pode compartilhá-lo com outros periféricos.

## Instalação

O projeto de referência usa o **M5Stack StickS3 (K150)** com ESP32-S3 e ESP-IDF 5.3.5. A biblioteca utiliza o driver nativo `driver/i2c_master.h` e dispensa componentes externos.

## Primeiro teste no StickS3

O M5PM1 usa o endereço I²C de 7 bits `0x6E`. A biblioteca configura o dispositivo em 100 kHz. No StickS3, SDA está no GPIO47 e SCL no GPIO48.


Se o projeto já inicializa o I²C, passe o barramento existente para `m5pm1_init()`.



## Como interpretar as fontes de alimentação

O registrador `PWR_SRC` (`0x04`) usa um bit por fonte. Vários bits podem estar ativos ao mesmo tempo.

| Bit | Máscara | Constante | Significado |
|---|---|---|---|
| 0 | `0x01` | `M5PM1_MASK_5VIN` | Entrada 5VIN válida |
| 1 | `0x02` | `M5PM1_MASK_5VINOUT` | Entrada 5VINOUT válida |
| 2 | `0x04` | `M5PM1_MASK_BATTERY` | Bateria válida |

Por exemplo, `0x05` combina `0x01` e `0x04`. O M5PM1 detectou 5VIN e bateria. **Essa leitura, por si só, não confirma que a bateria está carregando.** A tensão em milivolts também não fornece diretamente o percentual de carga.

Use `m5pm1_get_power_sources()` para obter a máscara completa. A função no singular, `m5pm1_get_power_source()`, escolhe uma fonte por prioridade de software, na ordem 5VIN, 5VINOUT e bateria. Ela retorna `M5PM1_UNKNOWN` quando nenhum bit está ativo. Os valores de `m5pm1_source_t` são identificadores e não servem como máscaras.


Na unidade testada, **PYG2 em nível alto habilitou L3B**. PYG2 pertence ao M5PM1. O GPIO38 do ESP32-S3 controla a luz de fundo separadamente. Para apagar apenas a iluminação, coloque o GPIO38 em nível baixo após configurá-lo como saída. Desligar L3B também afeta o circuito de áudio.

A ligação de PYG2 depende da placa. Confira o esquema elétrico antes de usar `m5pm1_set_l3b()` em outro modelo.

## Referência da API

Todas as funções retornam `esp_err_t`. Use o valor de saída somente quando a função retornar `ESP_OK`.

| Função | Operação |
|---|---|
| `m5pm1_init(&pmic, bus)` | Registra o dispositivo e testa a comunicação lendo o ID. |
| `m5pm1_get_id(&pmic, &id)` | Lê o registrador de identificação em um `uint8_t`. |
| `m5pm1_read_battery_mv(&pmic, &mv)` | Lê a tensão em milivolts em um `uint16_t`. |
| `m5pm1_get_power_sources(&pmic, &mask)` | Retorna as fontes válidas em uma máscara `uint8_t`. |
| `m5pm1_get_power_source(&pmic, &fonte)` | Seleciona uma fonte em `m5pm1_source_t`. |
| `m5pm1_set_ldo(&pmic, on)` | Habilita ou desabilita o regulador LDO. |
| `m5pm1_set_l3b(&pmic, on)` | Configura PYG2 como saída push-pull e controla L3B no StickS3. |
| `m5pm1_deinit(&pmic)` | Remove o dispositivo e preserva o barramento e o estado das saídas. |

Inicialize a estrutura com `{0}`. Se várias tarefas acessarem o mesmo M5PM1, proteja as chamadas com um mutex compartilhado. A atualização de um registrador envolve leitura, alteração e escrita.

## Referências

- [StickS3 — pinagem e esquema elétrico](https://docs.m5stack.com/en/core/StickS3)
- [Manual do M5PM1 — mapa de registradores, em chinês](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1207/M5PM1_Datasheet_CN.pdf)
- [Driver I²C do ESP-IDF 5.3.5 para ESP32-S3](https://docs.espressif.com/projects/esp-idf/en/v5.3.5/esp32s3/api-reference/peripherals/i2c.html)
