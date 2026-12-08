#ifndef PANACKELTY_TEST_SCHEMA_BYTES_H
#define PANACKELTY_TEST_SCHEMA_BYTES_H

#include <stdint.h>

/* Box[T] { value: T }, with expressions T, Str, Box[Str]. Deliberately literal
 * bytes rather than a production encoder, so reader/writer bugs cannot agree. */
static const uint8_t schema_bytes[] = {
    0,0,0,1, 0,0,0,3, 0,0,0,1, 0,0,0,1, 0,0,0,1,
    /* Record at 20; name at 33; binder at 36. */
    0, 0,0, 0,0, 0,4,'m','a','i','n', 0,3,'B','o','x',
    0,0,0,0, 0,0,0,0, 0,0,0,1,
    /* Type expressions at 48, 65, 82. */
    2, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    0, 0,0,0,5, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    1, 0,0,0,0, 255,255,255,255, 0,0,0,0, 0,0,0,1,
    /* Argument at 99; field name at 105; binder arity at 114. */
    0,0,0,1, 0,5,'v','a','l','u','e', 0,0,0,0, 0,0,0,1
};

#endif
