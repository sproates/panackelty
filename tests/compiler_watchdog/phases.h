#ifndef PANACK_COMPILER_WATCHDOG_PHASES_H
#define PANACK_COMPILER_WATCHDOG_PHASES_H
#include <string.h>

/* Both the observer and supervisor use the same semantic phase identity.
 * Indexed implementations retain the original phase's deadline and evidence. */
static const char *compiler_phase_name(const char *name)
{
    if (!strncmp(name, "$module", 7)) {
        const char *separator = strchr(name, '_');
        if (separator) name = separator + 1;
    }
    if (!strcmp(name, "check_module_guards_indexed")) return "check_module_guards";
    if (!strcmp(name, "check_module_effects_indexed")) return "check_module_effects";
    if (!strcmp(name, "check_module_bodies_explained_indexed")) return "check_module_bodies_explained";
    if (!strcmp(name, "check_typed_module_bodies_indexed")) return "check_typed_module_bodies";
    return name;
}

#endif
