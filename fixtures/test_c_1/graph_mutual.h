#ifndef GRAPH_MUTUAL_H
#define GRAPH_MUTUAL_H

#include <stddef.h>

#include "model_basic.h"

typedef struct GM_Node  GM_Node;
typedef struct GM_Edge  GM_Edge;
typedef struct GM_Graph GM_Graph;

struct GM_Label;  /* Defined in labels_detail.h */

struct GM_Node {
    MB_Value payload;     /* nested type from another header */
    GM_Edge **out_edges;
    size_t out_count;
};

struct GM_Edge {
    GM_Node *from;
    GM_Node *to;
    const struct GM_Label *label; /* pointer to incomplete type */
};

struct GM_Graph {
    GM_Node **nodes;
    size_t node_count;
    struct GM_Graph *next;        /* self-referential via tag */
};

#endif /* GRAPH_MUTUAL_H */

