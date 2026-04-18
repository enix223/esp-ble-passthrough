#ifndef UART_BRIDGE_H
#define UART_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

#include <HardwareSerial.h>

class UartBridge
{
public:
  using ReceiveCallback = void (*)(const uint8_t *data, size_t length, void *context);

  explicit UartBridge(HardwareSerial &serial);

  void begin(uint32_t baudRate, int rxPin, int txPin);
  void poll(ReceiveCallback callback, void *context);
  size_t write(const uint8_t *data, size_t length);

private:
  static constexpr size_t kReadBufferSize = 244;
  HardwareSerial &serial_;
};

#endif
