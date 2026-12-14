#ifndef PANACKELTY_VERIFY_H
#define PANACKELTY_VERIFY_H

#include "program.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Semantic verification is independent of source compilation and runtime checks. */

/* Borrows a decoded program; failure does not free it. */
bool verify(Program *p, const char **error);

/* Structural signature matching only; does not certify typed entry paths,
 * instruction operands, hidden environments or runtime value validity. */
bool verify_schema_functions(const Program *p, const char **error);

bool verify_call_edge(const Function *caller, const Function *callee,
                      bool builtin_pure, bool builtin_async, bool builtin_local, bool awaited);

#endif
