/* Standalone tests have no display loop or SDL locale. Mach-O requires definitions even for weak references. */
#include <stdint.h>
uint64_t display_frames(void) { return 0; }
int window_host_locale(char *lang, int nl, char *country, int nc) { return 0; }
