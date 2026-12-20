#include <induct/defs.h>
#include <induct/renderer.h>
#include <induct/utf8.h>
#include <induct/window.h>
#include <reduct/defs.h>

#if INDUCT_PLATFORM_LINUX
#include "platform/x11.c"
#else
/// @todo Implement PatchworkOS support.
#endif
