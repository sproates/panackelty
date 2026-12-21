/* Input is decoded and verified, never executed. No VM/host entry point is called. */
#include "decode.h"
#include "program.h"
#include "verify.h"

#include <stddef.h>
#include <stdint.h>

/* Covers the decoder's 1 MiB text payload plus framing. This is a campaign
 * bound, not a reduction of the runtime's supported artifact size. */
#define FUZZ_MAX_INPUT (2u * 1024u * 1024u)

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size > FUZZ_MAX_INPUT) {
        return 0;
    }
    Program program = {0};
    const char *error = NULL;
    if (decode(data, size, &program, &error)) {
        (void)verify(&program, &error);
    }
    free_program(&program);
    return 0;
}
