#pragma once
#include <stdint.h>
/* PCSG00615 creates its profile on a save worker, without SceSaveDataDialog.
 * Only the worker writes the files. The window owns the decision and the
 * renderer reports the game's "press to continue" strip. */
#ifdef __cplusplus
extern "C" {
#endif
enum { JC_IDLE, JC_ASK, JC_WRITING, JC_READY, JC_ERROR, JC_ADVANCE };
int jail_create_state(void);
void jail_create_accept(void);
void jail_create_prompt(void);
void jail_create_fallback(void);
void jail_create_continue(void);
int jail_create_input(uint64_t frame);
#ifdef __cplusplus
}
#endif
