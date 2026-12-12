#ifndef PANACKELTY_DECODE_H
#define PANACKELTY_DECODE_H

#include "program.h"
#include "schema.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Bounded v9 and opt-in v10 decoding. No runtime values or host operations are created here. */

#define MAX_ARTIFACT (16u * 1024u * 1024u)

/* Per-artifact retained schema metadata, call environments and typed headers.
 * Payload allocations and bounded decoding scratch are accounted separately. */
#define MAX_TYPED_RETAINED (256u * 1024u * 1024u)

bool decode(const uint8_t *data, size_t length, Program *p, const char **error);

/* Internal schema-section reader for the in-progress typed artifact format.
 * Standalone section API; v10 decode embeds these sections before functions.
 * Consumes the whole section, validates it and copies it into a budgeted owner.
 * Failure leaves *out NULL and the budget unchanged. The caller owns the returned
 * reference. Transient decoding arrays/text are separately bounded, outside the
 * retained-owner quota. See the typed artifact execution contract for layout. */
#define MAX_SCHEMA_SECTION (256u * 1024u)
VMSchemaStatus decode_schema(const uint8_t *data, size_t length, VMSchemaBudget *budget,
                             VMSchemaOwner **out);

/* Decode the two bounded sections atomically into one owner. The contract
 * section has its own counts and must be present, even when empty. Neither
 * section grants execution authority. Both input buffers may be discarded. */
#define MAX_SCHEMA_FUNCTION_SECTION (160u * 1024u)
VMSchemaStatus decode_schema_with_functions(const uint8_t *data, size_t length,
    const uint8_t *functions, size_t function_length, VMSchemaBudget *budget,
    VMSchemaOwner **out);

/* Three explicitly present sections; empty function/enum tables still carry
 * their headers. Publication is atomic across all tables and the shared quota. */
#define MAX_SCHEMA_VARIANT_SECTION (192u * 1024u)
VMSchemaStatus decode_schema_full(const uint8_t *data, size_t length,
    const uint8_t *functions, size_t function_length, const uint8_t *variants,
    size_t variant_length, VMSchemaBudget *budget, VMSchemaOwner **out);

#endif
