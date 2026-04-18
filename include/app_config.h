#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>

#ifndef APP_CFG_UART_BAUD
#define APP_CFG_UART_BAUD 115200
#endif

#ifndef APP_CFG_UART_RX_PIN
#define APP_CFG_UART_RX_PIN 16
#endif

#ifndef APP_CFG_UART_TX_PIN
#define APP_CFG_UART_TX_PIN 17
#endif

#ifndef APP_CFG_BLE_DEVICE_NAME
#define APP_CFG_BLE_DEVICE_NAME "BLE-UART-Passthrough"
#endif

#ifndef APP_CFG_BLE_SERVICE_UUID
#define APP_CFG_BLE_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#endif

#ifndef APP_CFG_BLE_WRITE_CHAR_UUID
#define APP_CFG_BLE_WRITE_CHAR_UUID "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#endif

#ifndef APP_CFG_BLE_NOTIFY_CHAR_UUID
#define APP_CFG_BLE_NOTIFY_CHAR_UUID "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#endif

#ifndef APP_CFG_BLE_MTU
#define APP_CFG_BLE_MTU 247
#endif

namespace AppConfig
{

  static constexpr uint32_t kLogBaudRate = 115200;
  static constexpr uint32_t kUartBaudRate = APP_CFG_UART_BAUD;
  static constexpr int kUartRxPin = APP_CFG_UART_RX_PIN;
  static constexpr int kUartTxPin = APP_CFG_UART_TX_PIN;
  static constexpr const char *kBleDeviceName = APP_CFG_BLE_DEVICE_NAME;
  static constexpr const char *kBleServiceUuid = APP_CFG_BLE_SERVICE_UUID;
  static constexpr const char *kBleWriteCharUuid = APP_CFG_BLE_WRITE_CHAR_UUID;
  static constexpr const char *kBleNotifyCharUuid = APP_CFG_BLE_NOTIFY_CHAR_UUID;
  static constexpr uint16_t kBleMtu = APP_CFG_BLE_MTU;

} // namespace AppConfig

#endif
