#ifndef BLE_BRIDGE_H
#define BLE_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

class BLEServer;
class BLECharacteristic;

class BleBridge
{
public:
  using ReceiveCallback = void (*)(const uint8_t *data, size_t length, void *context);

  BleBridge();

  bool begin(
      const char *deviceName,
      const char *serviceUuid,
      const char *writeCharUuid,
      const char *notifyCharUuid,
      uint16_t mtu,
      ReceiveCallback callback,
      void *context);

  void poll();
  void notify(const uint8_t *data, size_t length);
  bool isConnected() const;

  // Internal event handlers used by BLE callback adapter classes.
  void onWrite(const uint8_t *data, size_t length);
  void onConnect();
  void onDisconnect();

private:
  BLEServer *server_;
  BLECharacteristic *writeCharacteristic_;
  BLECharacteristic *notifyCharacteristic_;
  ReceiveCallback receiveCallback_;
  void *receiveContext_;
  bool connected_;
};

#endif
