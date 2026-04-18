#ifndef PASSTHROUGH_PACKET_H
#define PASSTHROUGH_PACKET_H

#include <stddef.h>
#include <stdint.h>

enum class PassthroughSource : uint8_t
{
  kBle = 0,
  kUart = 1,
};

struct PassthroughPacket
{
  static constexpr size_t kMaxPayloadSize = 244;

  PassthroughSource source;
  size_t length;
  uint8_t payload[kMaxPayloadSize];
};

void PassthroughPacket_Reset(PassthroughPacket &packet, PassthroughSource source);
bool PassthroughPacket_Load(PassthroughPacket &packet, const uint8_t *data, size_t length);
const char *PassthroughPacket_SourceName(PassthroughSource source);

#endif
