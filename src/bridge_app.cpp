#include "bridge_app.h"

#include <Arduino.h>

#include "app_config.h"
#include "passthrough_packet.h"

namespace
{
  HardwareSerial &GetUartPort()
  {
#if defined(CONFIG_IDF_TARGET_ESP32C3)
    return Serial1;
#else
    return Serial2;
#endif
  }

  void LogHexPayload(const char *prefix, const uint8_t *data, size_t length)
  {
    if (prefix == nullptr || data == nullptr || length == 0)
    {
      return;
    }

    Serial.print(prefix);
    for (size_t i = 0; i < length; ++i)
    {
      if (i > 0)
      {
        Serial.print(' ');
      }
      if (data[i] < 0x10)
      {
        Serial.print('0');
      }
      Serial.print(data[i], HEX);
    }
    Serial.println();
  }
} // namespace

BridgeApp::BridgeApp() : uartBridge_(GetUartPort()), bleBridge_() {}

void BridgeApp::begin()
{
  Serial.begin(AppConfig::kLogBaudRate);
  Serial.println();
  Serial.println("[APP] Booting BLE-UART passthrough...");
  Serial.println("[APP] User-defined parameters:");
  Serial.printf("[APP]   UART baud: %lu\n", static_cast<unsigned long>(AppConfig::kUartBaudRate));
  Serial.printf("[APP]   UART RX pin: %d\n", AppConfig::kUartRxPin);
  Serial.printf("[APP]   UART TX pin: %d\n", AppConfig::kUartTxPin);
  Serial.printf("[APP]   BLE device name: %s\n", AppConfig::kBleDeviceName);
  Serial.printf("[APP]   BLE service UUID: %s\n", AppConfig::kBleServiceUuid);
  Serial.printf("[APP]   BLE write UUID: %s\n", AppConfig::kBleWriteCharUuid);
  Serial.printf("[APP]   BLE notify UUID: %s\n", AppConfig::kBleNotifyCharUuid);
  Serial.printf("[APP]   BLE requested MTU: %u\n", static_cast<unsigned>(AppConfig::kBleMtu));

  uartBridge_.begin(
      AppConfig::kUartBaudRate,
      AppConfig::kUartRxPin,
      AppConfig::kUartTxPin);

  Serial.println("[APP] UART bridge initialized.");

  bool initialized = bleBridge_.begin(
      AppConfig::kBleDeviceName,
      AppConfig::kBleServiceUuid,
      AppConfig::kBleWriteCharUuid,
      AppConfig::kBleNotifyCharUuid,
      AppConfig::kBleMtu,
      &BridgeApp::HandleBleData,
      this);

  if (initialized)
  {
    Serial.println("[APP] BLE-UART passthrough started.");
  }
  else
  {
    Serial.println("[APP] Failed to initialize BLE bridge.");
  }
}

void BridgeApp::poll()
{
  uartBridge_.poll(&BridgeApp::HandleUartData, this);
  bleBridge_.poll();
}

void BridgeApp::HandleBleData(const uint8_t *data, size_t length, void *context)
{
  if (context == nullptr || data == nullptr || length == 0)
  {
    return;
  }

  BridgeApp *app = static_cast<BridgeApp *>(context);

  PassthroughPacket packet;
  PassthroughPacket_Reset(packet, PassthroughSource::kBle);
  if (!PassthroughPacket_Load(packet, data, length))
  {
    Serial.printf("[APP] Dropped BLE packet of invalid length: %u\n", static_cast<unsigned>(length));
    return;
  }

  Serial.printf("[APP] BLE -> UART (%u bytes)\n", static_cast<unsigned>(packet.length));
  LogHexPayload("[APP] BLE RX HEX: ", packet.payload, packet.length);
  app->uartBridge_.write(packet.payload, packet.length);
}

void BridgeApp::HandleUartData(const uint8_t *data, size_t length, void *context)
{
  if (context == nullptr || data == nullptr || length == 0)
  {
    return;
  }

  BridgeApp *app = static_cast<BridgeApp *>(context);

  PassthroughPacket packet;
  PassthroughPacket_Reset(packet, PassthroughSource::kUart);
  if (!PassthroughPacket_Load(packet, data, length))
  {
    Serial.printf("[APP] Dropped UART packet of invalid length: %u\n", static_cast<unsigned>(length));
    return;
  }

  Serial.printf("[APP] UART -> BLE (%u bytes)\n", static_cast<unsigned>(packet.length));
  LogHexPayload("[APP] UART RX HEX: ", packet.payload, packet.length);
  app->bleBridge_.notify(packet.payload, packet.length);
}
