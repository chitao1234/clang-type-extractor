#ifndef COMPLEX_VARIANT_H
#define COMPLEX_VARIANT_H

#include <stdint.h>

typedef struct CV_Value CV_Value;

struct CV_Span {
    const uint8_t *data;
    uint32_t       length;
};

typedef enum {
    CV_TAG_NONE = 0,
    CV_TAG_INT,
    CV_TAG_FLOAT,
    CV_TAG_RANGE,
    CV_TAG_SPAN,
    CV_TAG_CUSTOM = 100
} CV_Tag;

struct CV_Custom;  /* Intentionally incomplete. */

struct CV_Value {
    CV_Tag tag;
    union {
        int   i;
        float f;
        struct {
            int min;
            int max;
        } range;
        struct CV_Span span;
        struct {
            struct CV_Custom *ptr;
            void (*deleter)(struct CV_Custom *);
        } custom;
    } as;

    struct {
        unsigned is_const    : 1;
        unsigned is_volatile : 1;
        unsigned is_static   : 1;
        unsigned reserved    : 5;
    } flags;
};

/* Anonymous union and anonymous struct inside it. */
typedef struct CV_Compact {
    union {
        uint32_t u32;
        struct {
            uint16_t lo;
            uint16_t hi;
        };
    };
} CV_Compact;

/* Inline function using the typedef'ed name. */
static inline int cv_is_int(const CV_Value *v)
{
    return v && v->tag == CV_TAG_INT;
}

#endif /* COMPLEX_VARIANT_H */

