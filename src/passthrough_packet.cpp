#include "passthrough_packet.h"

#include <string.h>

void PassthroughPacket_Reset(PassthroughPacket &packet, PassthroughSource source)
{
  packet.source = source;
  packet.length = 0;
  memset(packet.payload, 0, sizeof(packet.payload));
}

bool PassthroughPacket_Load(PassthroughPacket &packet, const uint8_t *data, size_t length)
{
  if (data == nullptr || length == 0 || length > PassthroughPacket::kMaxPayloadSize)
  {
    return false;
  }

  memcpy(packet.payload, data, length);
  packet.length = length;
  return true;
}

const char *PassthroughPacket_SourceName(PassthroughSource source)
{
  switch (source)
  {
  case PassthroughSource::kBle:
    return "BLE";
  case PassthroughSource::kUart:
    return "UART";
  default:
    return "UNKNOWN";
  }
}
