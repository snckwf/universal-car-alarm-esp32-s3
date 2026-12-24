// config_pin.h - Collegamenti dell'ESP32-S3-DevKitC-1 N16R8
// Da non usare: 0, 3, 19, 20, 35-37, 43-46. Liberi: 10, 18, 38, 39, 48.
#pragma once
#include <stdint.h>

// Zone: filo del pulsante -> catodo 1N4148; anodo -> 47k a 3,3 V, 100 nF a massa, 1k verso il GPIO.
// Porta chiusa = HIGH, porta aperta = LOW.
constexpr uint8_t PIN_ZONA[6] = {4, 5, 6, 7, 15, 16};  // porte 1-4, portellone, cofano

constexpr uint8_t PIN_TELECOMANDO = 17;      // contatto canale 1 del ricevitore verso massa (impulso)
constexpr uint8_t PIN_NASCOSTO = 11;         // pulsante nascosto verso massa
constexpr uint8_t PIN_QUADRO = 12;           // collettore del BC337: LOW = quadro acceso
constexpr uint8_t PIN_ADC_AUTO = 1;          // partitore 1M / 220k + 100 nF
constexpr uint8_t PIN_ADC_TAMPONE = 2;       // partitore 1M / 220k + 100 nF

constexpr uint8_t PIN_RELE_SIRENA = 13;      // BC337, 1k in base
constexpr uint8_t PIN_RELE_FRECCE = 21;      // BC337, 1k in base
constexpr uint8_t PIN_RELE_BLOCCO = 47;      // BC337, 330 ohm in base
constexpr uint8_t PIN_RELE_MODEM = 40;       // BC337, 1k in base. HIGH = modem spento (contatto NC)
constexpr uint8_t PIN_LED = 14;              // LED sul tetto, 150 ohm

constexpr uint8_t PIN_SDA = 8;               // MPU6050
constexpr uint8_t PIN_SCL = 9;
constexpr uint8_t PIN_MODEM_TX = 41;         // TX dell'ESP32 -> RX del modem
constexpr uint8_t PIN_MODEM_RX = 42;         // RX dell'ESP32 <- TX del modem

constexpr float RAPPORTO_PARTITORE = (1000.0f + 220.0f) / 220.0f;
