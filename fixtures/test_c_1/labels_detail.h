#ifndef LABELS_DETAIL_H
#define LABELS_DETAIL_H

#include <stdint.h>

/* GM_Graph is defined in graph_mutual.h but we don't include it here. */
struct GM_Graph;

typedef struct GM_Label {
    const char           *name;
    uint32_t              id;
    const struct GM_Graph *owner; /* pointer to incomplete type */
} GM_Label;

#endif /* LABELS_DETAIL_H */

