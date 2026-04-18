#include "uart_bridge.h"

UartBridge::UartBridge(HardwareSerial &serial) : serial_(serial) {}

void UartBridge::begin(uint32_t baudRate, int rxPin, int txPin)
{
  serial_.begin(baudRate, SERIAL_8N1, rxPin, txPin);
}

void UartBridge::poll(ReceiveCallback callback, void *context)
{
  if (callback == nullptr)
  {
    return;
  }

  while (serial_.available() > 0)
  {
    uint8_t buffer[kReadBufferSize];
    size_t length = 0;

    while (serial_.available() > 0 && length < kReadBufferSize)
    {
      int value = serial_.read();
      if (value < 0)
      {
        break;
      }
      buffer[length++] = static_cast<uint8_t>(value);
    }

    if (length > 0)
    {
      callback(buffer, length, context);
    }
  }
}

size_t UartBridge::write(const uint8_t *data, size_t length)
{
  if (data == nullptr || length == 0)
  {
    return 0;
  }

  return serial_.write(data, length);
}
