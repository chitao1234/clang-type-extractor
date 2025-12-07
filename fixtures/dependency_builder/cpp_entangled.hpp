#pragma once

namespace telemetry {

struct CounterSample {
  unsigned long values[4];
};

namespace detail {
template <typename T, unsigned N>
struct SmallBuffer {
  T entries[N];
};

template <typename T>
struct TaggedRef {
  T *ptr;
  unsigned tag;
};
} // namespace detail

} // namespace telemetry

namespace util {

template <typename T>
struct Span {
  T *data;
  unsigned count;
};

template <typename T>
struct Deferred {
  T (*factory)(void *);
  void *opaque;
};

template <typename T>
struct RefCounted {
  unsigned refcount;
  T value;
};

} // namespace util

namespace transport {
namespace proto {
inline namespace v2 {

template <typename Payload, typename Policy>
struct Envelope;

template <typename Key, typename Value>
struct MapEntry {
  Key key;
  Value value;
  MapEntry<Key, Value> *next;
};

template <typename Payload, typename Policy>
struct Envelope {
  Payload *payload;
  Policy *policy;
  MapEntry<Payload *, Policy *> *bindings;
};

namespace detail {
template <typename Node>
struct IntrusiveList {
  Node *head;
};

template <typename Payload, typename Policy>
struct EnvelopeSlot {
  Envelope<Payload, Policy> *current;
  IntrusiveList<Envelope<Payload, Policy>> *list;
};

template <typename Payload, typename Policy>
using EnvelopePtr = Envelope<Payload, Policy> *;
} // namespace detail

} // inline namespace v2

namespace detail {
template <typename Payload, typename Policy>
struct EnvelopeBatch {
  proto::v2::detail::EnvelopeSlot<Payload, Policy> slots[2];
};
} // namespace detail

} // namespace proto
} // namespace transport

namespace core {

struct ReactorContext {
  unsigned id;
  telemetry::detail::TaggedRef<const char> name;
};

namespace scheduler {
template <typename T>
struct Task {
  util::Deferred<T> deferred;
  util::RefCounted<T> cached;
};
} // namespace scheduler

} // namespace core

namespace transport {
namespace engine {

struct Diagnostics;

struct EndpointConfig {
  unsigned long long token;
  proto::v2::MapEntry<const char *, util::Span<unsigned char>> *attributes;
};

using ConfigEntry =
    proto::v2::MapEntry<EndpointConfig, util::Deferred<EndpointConfig>>;
using EnvelopeChain =
    proto::v2::detail::IntrusiveList<proto::v2::Envelope<EndpointConfig, Diagnostics>>;
using SlotArray = proto::detail::EnvelopeBatch<EndpointConfig, Diagnostics>;

struct DriverState {
  EnvelopeChain active;
  SlotArray slots;
  core::ReactorContext *context;
};

struct Diagnostics {
  telemetry::CounterSample counters;
  util::Span<const char *> tags;
  proto::v2::detail::EnvelopePtr<Diagnostics, Diagnostics> self;
};

struct DriverHarness {
  DriverState *state;
  ConfigEntry *config_graph;
  Diagnostics diag;
  core::scheduler::Task<Diagnostics> diag_task;
};

} // namespace engine
} // namespace transport
