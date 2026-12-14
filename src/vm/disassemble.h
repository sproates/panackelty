#ifndef PANACKELTY_DISASSEMBLE_H
#define PANACKELTY_DISASSEMBLE_H
#include "program.h"
#include <stdio.h>

/* Diagnostic listing of an already verified v10 program. Never executes code.
 * Strings are escaped; schema operands are owner-local expression indexes.
 * This is an inspection format, not a lossless assembly language. */
bool disassemble_program(FILE *output, const Program *program);
#endif
