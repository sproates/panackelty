#ifndef PANACKELTY_TEST_SCHEMA_VARIANT_BYTES_H
#define PANACKELTY_TEST_SCHEMA_VARIANT_BYTES_H
#include <stdint.h>

/* Toolchain Option[T], types Str, T, Option[Str], Int, plus a nongeneric
 * function binder. Literal bytes are independent of the production reader. */
static const uint8_t variant_schema_bytes[] = {
    0,0,0,1, 0,0,0,4, 0,0,0,1, 0,0,0,0, 0,0,0,2,
    2, 0,0, 0,0, 0,4,'c','o','r','e', 0,6,'O','p','t','i','o','n',
    0,0,0,0, 0,0,0,0, 0,0,0,0,
    0, 0,0,0,5, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    2, 0,0,0,0, 0,0,0,0, 0,0,0,0, 0,0,0,0,
    1, 0,0,0,0, 255,255,255,255, 0,0,0,0, 0,0,0,1,
    0, 0,0,0,1, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    0,0,0,0, 0,0,0,1, 0,0,0,0
};
static const uint8_t variant_function_bytes[] = {
    0,0,0,1, 0,0,0,1,
    0,0,0,7, 0,0,0,1, 0,0,0,0, 0,0,0,1, 0,0,0,2, 1,
    0,0,0,2
};
static const uint8_t variant_bytes[] = {
    0,0,0,1, 0,0,0,2, 0,0,0,1,
    0,0,0,0, 0,0,0,0, 0,0,0,2,
    0,4,'N','o','n','e', 0,0,0,0, 0,0,0,0,
    0,4,'S','o','m','e', 0,0,0,0, 0,0,0,1,
    0,0,0,1
};
#endif
