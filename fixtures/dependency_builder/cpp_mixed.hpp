#pragma once

namespace meta {

template <typename T, typename U>
struct Pair {
  T first;
  U second;
};

template <typename T>
struct Identity {
  using type = T;
};

template <typename T>
using Id = typename Identity<T>::type;

template <typename T>
struct Buffer {
  T value;
};

} // namespace meta

namespace lattice {
inline namespace v1 {

template <typename State>
struct Node {
  State data;
  Node<State> *next;
};

namespace detail {
template <typename State, typename Traits>
struct Binding {
  Node<State> *root;
  typename Traits::Policy *policy;
};
} // namespace detail

} // inline namespace v1
} // namespace lattice

namespace runtime {

struct Clock {
  unsigned tick;
};

namespace detail {
template <typename State>
struct Timeline {
  lattice::v1::Node<State> *cursor;
  Clock *clock;
};
} // namespace detail

} // namespace runtime

namespace orchestration {

namespace detail {
template <typename Stage, typename Traits>
struct StageState {
  lattice::v1::detail::Binding<Stage, Traits> binding;
  runtime::detail::Timeline<Stage> timeline;
};
} // namespace detail

struct StageTraits {
  struct Policy;
};

struct StageTraits::Policy {
  runtime::Clock *clock;
};

struct StageDescriptor {
  unsigned id;
  meta::Buffer<const char *> name;
};

template <typename Stage>
using StageQueue = lattice::v1::Node<Stage>;

struct Coordinator {
  detail::StageState<StageDescriptor, StageTraits> state;
  StageQueue<StageDescriptor> *queue;
  lattice::v1::Node<StageQueue<StageDescriptor>> *meta_queue;
};

} // namespace orchestration
