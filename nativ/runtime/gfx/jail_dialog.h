#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { JD_OPTIONS, JD_FIGHT, JD_STORY, JD_SYSTEM } JailDialogTopic;
typedef struct { JailDialogTopic topic; const char *ru, *en, *jp; } JailDialogMessage;
/* The guest owns the operation and selection. Snapshot one complete set of
 * UI draws per flip. A stale click must never confirm a different dialog. */
typedef struct {
    const JailDialogMessage *message;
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
