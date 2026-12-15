#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* The guest owns the operation and selection. Snapshot one complete set of
 * UI draws per flip. A stale click must never confirm a different dialog. */
typedef struct {
    char text[1024];
    int count, selected, question;
    unsigned serial;
} JailDialog;
void jail_dialog_present(void);
int jail_dialog_view(JailDialog *out);
void jail_dialog_click(unsigned serial, int index);
unsigned jail_dialog_input(uint64_t frame);
#ifdef __cplusplus
}
#endif
