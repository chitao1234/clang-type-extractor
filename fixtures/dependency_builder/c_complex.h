#pragma once

#include <stdint.h>

typedef struct DeviceContext DeviceContext;
typedef struct PacketHeader PacketHeader;

struct PacketSummary;
struct PacketBuffer;
struct BusController;

struct DeviceId {
  uint16_t vendor;
  uint16_t product;
};

struct PacketHeader {
  uint32_t opcode;
  struct PacketBuffer *owner;
  struct PacketSummary *summary;
};

struct Diagnostics {
  struct DeviceId id;
  DeviceContext *ctx;
  PacketHeader last_packet;
};

struct PacketSummary {
  PacketHeader *sequence[3];
  struct Diagnostics *origin;
};

struct DeviceOperations;

struct PacketBuffer {
  PacketHeader headers[8];
  struct DeviceOperations *ops;
};

struct BusController {
  struct PacketBuffer *(*allocate)(struct BusController *, struct DeviceId);
  void (*release)(struct BusController *, struct PacketBuffer *);
};

struct DeviceOperations {
  PacketHeader *(*dispatch)(DeviceContext *, struct PacketBuffer *);
  void (*rebind)(DeviceContext *, struct BusController *);
};

struct DeviceContext {
  struct DeviceId id;
  struct BusController *bus;
  struct DeviceOperations *ops;
  struct PacketSummary summaries[2];
  struct Diagnostics diag;
  PacketHeader inline_packet;
};

