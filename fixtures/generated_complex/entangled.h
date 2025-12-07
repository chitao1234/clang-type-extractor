#pragma once

// Forward declarations
struct Node;
struct Edge;
struct Mesh;

// Enum used in cycle
enum NodeType { NODE_ROOT, NODE_LEAF, NODE_INTERNAL };

// Cycle 1: Node <-> Edge (Standard Graph)
struct Node {
  enum NodeType type;
  struct Edge *first_edge;
  struct Node *next_sibling;
};

struct Edge {
  struct Node *target;
  struct Edge *next_edge;
};

// Cycle 2: Indirect recursion via Function Pointers
struct State;
struct Event;

typedef void (*EventHandler)(struct State *s, struct Event *e);

struct Event {
  int id;
  struct State *source;
};

struct State {
  EventHandler handler;
  struct State *history;
};

// Cycle 3: Union participation
struct Variant;
struct Composite;

typedef union Payload {
  int i;
  struct Composite *comp; // Pointer to struct containing this union
} Payload;

struct Variant {
  int tag;
  Payload data;
};

struct Composite {
  struct Variant v; // Contains Payload, which points to Composite
  struct Composite *parent;
};

// Cycle 4: The "Spaghetti" - multiple types referencing each other
// Testing correct ordering of extraction
struct Alpha;
struct Beta;
struct Gamma;
struct Delta;

struct Alpha {
  struct Beta *b;  // Pointer to Beta (incomplete ok)
  struct Gamma *g; // Pointer to Gamma (incomplete ok)
};

struct Beta {
  struct Alpha a;  // Value of Alpha (must be complete)
  struct Delta *d; // Pointer to Delta (incomplete ok)
};

struct Gamma {
  struct Beta b;   // Value of Beta (must be complete)
  struct Alpha *a; // Pointer to Alpha (complete)
};

struct Delta {
  struct Gamma *g;    // Pointer to Gamma (complete)
  struct Alpha a_val; // Value of Alpha (complete)
};
