#include "disassemble.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static char *listing(Program *program)
{
    FILE *file = tmpfile();
    assert(file && disassemble_program(file, program));
    assert(!fflush(file));
    long length = ftell(file);
    assert(length >= 0 && length < 32768);
    char *result = malloc((size_t)length + 1);
    assert(result);
    rewind(file);
    assert(fread(result, 1, (size_t)length, file) == (size_t)length);
    result[length] = 0;
    assert(!fclose(file));
    return result;
}
int main(void)
{
    char *items[] = {"x", "line\n\"\\"};
    uint32_t arguments[] = {7, 8};
    Instruction code[OP_TYPED_HOST_CALL + 1] = {0};
    for (size_t i = 0; i < sizeof(code) / sizeof(code[0]); i++) {
        code[i].op = (uint8_t)i;
        code[i].name = "callee";
        code[i].name2 = "value";
        code[i].arity = 2;
        code[i].count = 2;
        code[i].target = 123;
        code[i].items = items;
    }
    for (size_t i = 0; i < sizeof(code) / sizeof(code[0]); i++) {
        if (i == OP_TYPED_CALL || i == OP_TYPED_AWAIT_CALL || i == OP_TYPED_CLOSURE ||
            i == OP_TYPED_TCP_AWAIT || i == OP_TYPED_HTTP_CALL || i == OP_TYPED_HOST_CALL)
            code[i].type_arguments = arguments;
    }
    code[OP_INTERPOLATE].target = 0;
    code[0].constant.tag = 3;
    code[0].constant.text = "a\0b\n";
    code[0].constant.text_length = 4;
    Function function = {.name = "main", .params = items, .param_count = 2,
                         .ins = code, .ins_count = sizeof(code) / sizeof(code[0])};
    /* Renderer unit inputs: verification itself is covered at the CLI boundary. */
    Program program = {.count = 1, .functions = &function, .typed_version = 10,
                       .verified_typed = true, .verified_function_order = true};
    char *output = listing(&program);
    const char *expected[] = {
        "0|CONST|Str:\"a\\x00b\\x0a\"", "1|LOAD|\"callee\"", "2|STORE|\"callee\"",
        "3|POP\n", "4|UNARY|operator=-", "5|BINARY|operator=+", "6|MAKE_RANGE\n",
        "7|MAKE_ARRAY|count=2", "8|INDEX_GET\n", "9|INTERPOLATE|[\"x\",\"line\\x0a\\\"\\\\\"]",
        "10|ITER_INIT|\"callee\"", "11|ITER_NEXT|\"callee\"|\"value\"|target=123",
        "12|MAKE_RECORD|\"callee\"|[", "13|FIELD_GET|\"callee\"",
        "14|MAKE_VARIANT|\"callee\"|\"value\"|count=2", "15|MATCH_VARIANT|\"callee\"|target=123",
        "16|MATCH_FAIL\n", "17|CALL|\"callee\"|arity=2", "18|JUMP_FALSE|target=123", "19|JUMP|target=123",
        "20|RETURN\n", "21|CALL_VALUE|arity=2", "22|AWAIT_CALL|\"callee\"|arity=2", "23|AWAIT_VALUE|arity=2",
        "24|TYPED_RECORD|type=t123|count=2", "25|TYPED_CALL|\"callee\"|arity=2|types=[t7,t8]\n",
        "26|TYPED_CONVERT|from=t123|to=t2", "27|TYPED_VARIANT|type=t123|variant=2|count=2",
        "28|TYPED_MATCH|type=t2|variant=2|target=123", "29|TYPED_AWAIT_CALL|\"callee\"|arity=2|types=[t7,t8]\n",
        "30|TYPED_NATIVE_AWAIT|\"callee\"|arity=2|result=t123", "31|TYPED_FUNCTION|\"callee\"|type=t123",
        "32|TYPED_CLOSURE|\"callee\"|arity=2|types=[t7,t8]|type=t123", "33|TYPED_STATE_CREATE|\"callee\"|type=t123",
        "34|TYPED_TCP_AWAIT|\"callee\"|arity=2|types=[t7,t8]|result=t123",
        "35|TYPED_HTTP_CALL|\"callee\"|arity=2|types=[t7,t8]|result=t123",
        "36|TYPED_HOST_CALL|\"callee\"|arity=2|types=[t7,t8]|result=t123"
    };
    assert(sizeof(expected) / sizeof(expected[0]) == sizeof(code) / sizeof(code[0]));
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) assert(strstr(output, expected[i]));
    free(output);
    function.ins_count = 1;
    pn_big_init(&code[0].constant.number);
    for (unsigned tag = 0; tag <= 5; tag++) {
        code[0].constant.tag = (uint8_t)tag;
        code[0].constant.boolean = true;
        code[0].constant.exponent = -2;
        output = listing(&program);
        const char *values[] = {"Nat:0", "Int:0", "DecParts:-0e-2", "Str:\"a\\x00b\\x0a\"", "Bool:true", "Void"};
        assert(strstr(output, values[tag]));
        free(output);
    }
    pn_big_free(&code[0].constant.number);
    FILE *file = tmpfile();
    assert(file);
    program.verified_typed = false;
    assert(!disassemble_program(file, &program) && ftell(file) == 0);
    fclose(file);
    program.verified_typed = true;
    file = fopen("/dev/null", "r");
    assert(file);
    setvbuf(file, NULL, _IONBF, 0);
    assert(!disassemble_program(file, &program));
    fclose(file);
    puts("disassembly: all 37 opcodes, constants, escaping and output failures passed");

    return 0;
}
