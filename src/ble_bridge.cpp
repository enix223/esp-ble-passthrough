#include "ble_bridge.h"

#include <ctype.h>

#include <Arduino.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

namespace
{

  bool IsHexString(const String &value)
  {
    if (value.length() == 0)
    {
      return false;
    }

    for (size_t i = 0; i < value.length(); ++i)
    {
      if (!isxdigit(static_cast<unsigned char>(value[i])))
      {
        return false;
      }
    }
    return true;
  }

  String NormalizeUuid(const char *rawUuid)
  {
    if (rawUuid == nullptr)
    {
      return String();
    }

    String uuid(rawUuid);
    uuid.trim();
    uuid.toLowerCase();

    if (uuid.startsWith("0x"))
    {
      uuid = uuid.substring(2);
    }

    // Expand 16-bit and 32-bit short UUID forms to Bluetooth base UUID.
    if (IsHexString(uuid) && uuid.length() == 4)
    {
      return String("0000") + uuid + "-0000-1000-8000-00805f9b34fb";
    }

    if (IsHexString(uuid) && uuid.length() == 8)
    {
      return uuid + "-0000-1000-8000-00805f9b34fb";
    }

    return uuid;
  }

  class BridgeServerCallbacks : public BLEServerCallbacks
  {
  public:
    explicit BridgeServerCallbacks(BleBridge *bridge) : bridge_(bridge) {}

    void onConnect(BLEServer *server) override
    {
      (void)server;
      if (bridge_ != nullptr)
      {
        bridge_->onConnect();
      }
    }

    void onDisconnect(BLEServer *server) override
    {
      (void)server;
      if (bridge_ != nullptr)
      {
        bridge_->onDisconnect();
      }
    }

  private:
    BleBridge *bridge_;
  };

  class BridgeWriteCallbacks : public BLECharacteristicCallbacks
  {
  public:
    explicit BridgeWriteCallbacks(BleBridge *bridge) : bridge_(bridge) {}

    void onWrite(BLECharacteristic *characteristic) override
    {
      if (bridge_ == nullptr || characteristic == nullptr)
      {
        return;
      }

      String value = characteristic->getValue();
      if (value.length() > 0)
      {
        bridge_->onWrite(
            reinterpret_cast<const uint8_t *>(value.c_str()),
            value.length());
      }
    }

  private:
    BleBridge *bridge_;
  };

} // namespace

BleBridge::BleBridge()
    : server_(nullptr),
      writeCharacteristic_(nullptr),
      notifyCharacteristic_(nullptr),
      receiveCallback_(nullptr),
      receiveContext_(nullptr),
      connected_(false) {}

bool BleBridge::begin(
    const char *deviceName,
    const char *serviceUuid,
    const char *writeCharUuid,
    const char *notifyCharUuid,
    uint16_t mtu,
    ReceiveCallback callback,
    void *context)
{
  if (deviceName == nullptr || serviceUuid == nullptr || writeCharUuid == nullptr || notifyCharUuid == nullptr)
  {
    return false;
  }

  receiveCallback_ = callback;
  receiveContext_ = context;

  const String normalizedServiceUuid = NormalizeUuid(serviceUuid);
  const String normalizedWriteCharUuid = NormalizeUuid(writeCharUuid);
  const String normalizedNotifyCharUuid = NormalizeUuid(notifyCharUuid);

  if (normalizedServiceUuid.length() == 0 || normalizedWriteCharUuid.length() == 0 || normalizedNotifyCharUuid.length() == 0)
  {
    return false;
  }

  const bool useSingleCharacteristic = (normalizedWriteCharUuid == normalizedNotifyCharUuid);

  BLEDevice::init(deviceName);
  BLEDevice::setPower(ESP_PWR_LVL_P9);
  // BLEDevice::setMTU expects 24..517.
  uint16_t effectiveMtu = mtu;
  if (effectiveMtu <= 23)
  {
    effectiveMtu = 24;
  }
  if (effectiveMtu > 517)
  {
    effectiveMtu = 517;
  }

  Serial.println("[BLE] Initializing BLE bridge...");
  Serial.printf("[BLE]   Device name: %s\n", deviceName);
  Serial.printf("[BLE]   Service UUID (normalized): %s\n", normalizedServiceUuid.c_str());
  Serial.printf("[BLE]   Write UUID (normalized): %s\n", normalizedWriteCharUuid.c_str());
  Serial.printf("[BLE]   Notify UUID (normalized): %s\n", normalizedNotifyCharUuid.c_str());
  Serial.printf("[BLE]   Requested MTU: %u, Effective MTU: %u\n", static_cast<unsigned>(mtu), static_cast<unsigned>(effectiveMtu));
  Serial.printf("[BLE]   Characteristic mode: %s\n", useSingleCharacteristic ? "single (write+notify)" : "separate");

  BLEDevice::setMTU(effectiveMtu);

  server_ = BLEDevice::createServer();
  if (server_ == nullptr)
  {
    return false;
  }

  server_->setCallbacks(new BridgeServerCallbacks(this));

  BLEService *service = server_->createService(normalizedServiceUuid.c_str());
  if (service == nullptr)
  {
    return false;
  }

  if (useSingleCharacteristic)
  {
    writeCharacteristic_ = service->createCharacteristic(
        normalizedWriteCharUuid.c_str(),
        BLECharacteristic::PROPERTY_WRITE |
            BLECharacteristic::PROPERTY_WRITE_NR |
            BLECharacteristic::PROPERTY_NOTIFY);
    notifyCharacteristic_ = writeCharacteristic_;
  }
  else
  {
    writeCharacteristic_ = service->createCharacteristic(
        normalizedWriteCharUuid.c_str(),
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
    notifyCharacteristic_ = service->createCharacteristic(
        normalizedNotifyCharUuid.c_str(),
        BLECharacteristic::PROPERTY_NOTIFY);
  }

  if (writeCharacteristic_ == nullptr || notifyCharacteristic_ == nullptr)
  {
    Serial.println("[BLE] Characteristic creation failed.");
    return false;
  }

  writeCharacteristic_->setCallbacks(new BridgeWriteCallbacks(this));
  notifyCharacteristic_->addDescriptor(new BLE2902());

  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(normalizedServiceUuid.c_str());
  advertising->setAdvertisementType(ADV_TYPE_IND);
  advertising->setScanResponse(true);
  advertising->setMinInterval(0x20);
  advertising->setMaxInterval(0x40);
  advertising->setMinPreferred(0x06);
  advertising->setMaxPreferred(0x12);
  BLEDevice::startAdvertising();
  Serial.println("[BLE] Advertising started.");

  return true;
}

void BleBridge::poll() {}

void BleBridge::notify(const uint8_t *data, size_t length)
{
  if (!connected_ || notifyCharacteristic_ == nullptr || data == nullptr || length == 0)
  {
    return;
  }

  const size_t chunkSize = 20;
  size_t offset = 0;

  while (offset < length)
  {
    size_t remaining = length - offset;
    size_t currentChunk = remaining > chunkSize ? chunkSize : remaining;

    // BLECharacteristic::setValue expects a non-const pointer in this API.
    notifyCharacteristic_->setValue(const_cast<uint8_t *>(data + offset), currentChunk);
    notifyCharacteristic_->notify();
    offset += currentChunk;
  }

  Serial.printf("[BLE] Notified %u bytes in %u chunk(s).\n",
                static_cast<unsigned>(length),
                static_cast<unsigned>((length + chunkSize - 1) / chunkSize));
}

bool BleBridge::isConnected() const
{
  return connected_;
}

void BleBridge::onWrite(const uint8_t *data, size_t length)
{
  Serial.printf("[BLE] Received write payload: %u bytes\n", static_cast<unsigned>(length));

  if (receiveCallback_ != nullptr && data != nullptr && length > 0)
  {
    receiveCallback_(data, length, receiveContext_);
  }
}

void BleBridge::onConnect()
{
  connected_ = true;
  Serial.println("[BLE] Client connected.");
}

void BleBridge::onDisconnect()
{
  connected_ = false;
  BLEDevice::startAdvertising();
  Serial.println("[BLE] Client disconnected. Advertising restarted.");
}
