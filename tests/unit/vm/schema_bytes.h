#ifndef PANACKELTY_TEST_SCHEMA_BYTES_H
#define PANACKELTY_TEST_SCHEMA_BYTES_H

#include <stdint.h>
#include <string.h>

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

/* A separate generic binder and expression T for a sparse async function at
 * executable index 7, taking (T, Box[Str]) and returning Nat. Contract fields
 * deliberately differ so swapped decode destinations cannot silently agree. */
static const uint8_t schema_function_bytes[] = {
    0,0,0,1, 0,0,0,2,
    0,0,0,7, 0,0,0,1, 0,0,0,0, 0,0,0,2, 0,0,0,4, 2,
    0,0,0,3, 0,0,0,2
};

#define SCHEMA_FUNCTION_FIXTURE_SIZE 156
static void schema_function_fixture(uint8_t bytes[SCHEMA_FUNCTION_FIXTURE_SIZE])
{
    const uint8_t parameter[] = {
        2, 0,0,0,0, 0,0,0,1, 0,0,0,0, 0,0,0,0
    };
    const uint8_t natural[] = {
        0, 0,0,0,0, 255,255,255,255, 0,0,0,0, 0,0,0,0
    };
    memcpy(bytes, schema_bytes, 99);
    bytes[7] = 5; /* Five type expressions. */
    bytes[19] = 2; /* Two binders. */
    memcpy(bytes + 99, parameter, sizeof(parameter));
    memcpy(bytes + 116, natural, sizeof(natural));
    memcpy(bytes + 133, schema_bytes + 99, sizeof(schema_bytes) - 99);
    bytes[152] = bytes[153] = bytes[154] = 0;
    bytes[155] = 1;
}

#endif
