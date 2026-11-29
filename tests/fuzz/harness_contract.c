/* Check the harness boundary without linking execution or host implementations. */
#include "decode.h"
#include "program.h"
#include "verify.h"

#include <assert.h>
#include <stdint.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);
static unsigned decoded;
static unsigned verified;
static unsigned freed;

bool decode(const uint8_t *data, size_t length, Program *program, const char **error)
{
    (void)program;
    (void)error;
    decoded++;
    return length != 0 && data[0] != 0;
}

bool verify(Program *program, const char **error)
{
    (void)program;
    (void)error;
    verified++;
    return false;
}

void free_program(Program *program)
{
    (void)program;
    freed++;
}

int main(void)
{
    const uint8_t accepted[] = {1};
    const uint8_t rejected[] = {0};
    LLVMFuzzerTestOneInput(NULL, 0);
    LLVMFuzzerTestOneInput(rejected, sizeof(rejected));
    LLVMFuzzerTestOneInput(accepted, sizeof(accepted));
    assert(decoded == 3 && verified == 1 && freed == 3);
    LLVMFuzzerTestOneInput(NULL, 2u * 1024u * 1024u + 1u);
    assert(decoded == 3 && verified == 1 && freed == 3);
    return 0;
}
