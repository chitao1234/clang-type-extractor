#ifndef API_TYPES_H
#define API_TYPES_H

#include <stddef.h>

#include "model_basic.h"
#include "graph_mutual.h"

typedef struct API_Context    API_Context;
typedef struct API_Operations API_Operations;
typedef struct API_Error      API_Error;

typedef void (*API_LogFn)(void *user_data, const char *fmt, ...);

/* Function pointer taking a type from another header. */
typedef int (*API_VisitorFn)(MB_Node *node, void *user_data);

typedef struct API_Range {
    size_t begin;
    size_t end;
} API_Range;

typedef struct API_Statistics {
    unsigned long node_count;
    unsigned long edge_count;
    double        average_degree;
} API_Statistics;

/* Mutually referencing via pointers to incomplete types. */
struct API_Operations {
    API_Error *(*init)(API_Context **ctx, const char *name);
    void (*shutdown)(API_Context *ctx);
    int (*visit_graph)(API_Context *ctx,
                       GM_Graph *graph,
                       API_VisitorFn visitor,
                       void *user_data);
    const API_Statistics *(*get_stats)(const API_Context *ctx);
};

struct API_Context {
    const API_Operations *ops;
    void *user_data;
    API_LogFn log_fn;
};

/* Intentionally never defined anywhere. */
typedef struct ExternalHandleImpl *ExternalHandle;

struct API_Error {
    int          code;
    const char  *message;
    ExternalHandle debug_handle; /* pointer to truly opaque type */
    API_Range   location;
};

#endif /* API_TYPES_H */

