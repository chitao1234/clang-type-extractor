#ifndef MODEL_BASIC_H
#define MODEL_BASIC_H

#include <stddef.h>
#include <stdint.h>

typedef struct MB_Node       MB_Node;
typedef struct MB_Owner      MB_Owner;
typedef struct MB_Attributes MB_Attributes;

/* Forward declaration via typedef above; definition comes later. */

struct MB_Node {
    const char *name;
    MB_Node *next_sibling;       /* self-reference using typedef name */
    MB_Node *first_child;
    MB_Attributes *attrs;        /* pointer to incomplete type */
};

struct MB_Attributes {
    unsigned is_enabled : 1;
    unsigned is_dirty   : 1;
    unsigned reserved   : 6;
    uint8_t priority;
};

struct MB_Owner {
    MB_Node *root;
    size_t node_count;
};

typedef enum {
    MB_KIND_INVALID = 0,
    MB_KIND_INT,
    MB_KIND_FLOAT,
    MB_KIND_STRING,
} MB_Kind;

typedef struct MB_Value {
    MB_Kind kind;
    union {
        int         i;
        double      d;
        const char *s;
    } u;
} MB_Value;

#endif /* MODEL_BASIC_H */

