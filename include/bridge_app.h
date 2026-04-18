#ifndef BRIDGE_APP_H
#define BRIDGE_APP_H

#include "ble_bridge.h"
#include "uart_bridge.h"

class BridgeApp
{
public:
  BridgeApp();

  void begin();
  void poll();

private:
  UartBridge uartBridge_;
  BleBridge bleBridge_;

  static void HandleBleData(const uint8_t *data, size_t length, void *context);
  static void HandleUartData(const uint8_t *data, size_t length, void *context);
};

#endif
