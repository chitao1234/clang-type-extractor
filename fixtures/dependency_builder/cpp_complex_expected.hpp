// Fixture: model::DriverFacade extraction (C++)
// Exercises templates, namespace-qualified aliases, and nested dependencies.

#pragma once

namespace detail {
struct Tag {
  unsigned id;
  const char *label;
};

struct Metrics {
  unsigned long long counters[4];
  const Tag *tag;
};

template <typename T>
struct Node {
  T *payload;
  Node<T> *next;
  const Tag *tag;
};
} // namespace detail

namespace model {
struct ConfigBlock;

namespace diagnostics {
using MetricsPtr = detail::Metrics *;
struct Snapshot;
class Reporter;
} // namespace diagnostics

using PacketChain = detail::Node<ConfigBlock>;

struct ConfigBlock {
  const detail::Tag *tag;
  PacketChain *chain;
};

namespace diagnostics {
struct Snapshot {
  detail::Node<ConfigBlock> *blocks;
  const detail::Tag *tag;
};

class Reporter {
public:
  Reporter();
  Snapshot capture(const ConfigBlock &source) const;

private:
  MetricsPtr metrics_;
};
} // namespace diagnostics

struct DeviceShell {
  ConfigBlock config;
  diagnostics::Reporter *reporter;
};

struct DriverFacade {
  DeviceShell shell;
  detail::Node<DeviceShell> *live_nodes;
  diagnostics::Reporter reporter;
};

} // namespace model
