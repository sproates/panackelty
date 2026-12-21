/* Finite corpus replay also works with toolchains that omit libFuzzer. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int main(int argc, char **argv)
{
    LLVMFuzzerTestOneInput(NULL, 0);
    for (int i = 1; i < argc; i++) {
        FILE *file = fopen(argv[i], "rb");
        if (!file || fseek(file, 0, SEEK_END)) {
            return 1;
        }
        long length = ftell(file);
        if (length < 0 || length > 2 * 1024 * 1024 || fseek(file, 0, SEEK_SET)) {
            return 1;
        }
        uint8_t *bytes = malloc((size_t)length + 1);
        if (!bytes || fread(bytes, 1, (size_t)length, file) != (size_t)length || fclose(file)) {
            return 1;
        }
        LLVMFuzzerTestOneInput(bytes, (size_t)length);
        free(bytes);
    }
    printf("bytecode fuzz replay: %d corpus inputs and empty input passed\n", argc - 1);
    return 0;
}
