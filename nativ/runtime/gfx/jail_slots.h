#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { SLOT_ROWS=5, SLOT_W=130, SLOT_H=71 };
typedef struct {
    int number, occupied, locked;
    char name[256], date[11], time[9], play[10];
    uint16_t photo[SLOT_H][SLOT_W];
} JailSlot;
typedef struct {
    int saving, selected;
    unsigned serial;
    JailSlot rows[SLOT_ROWS];
} JailSlots;
void jail_slots_present(void);
int jail_slots_view(JailSlots *out);
void jail_slots_click(unsigned serial,int row,unsigned action);
unsigned jail_slots_input(uint64_t frame,unsigned physical);
#ifdef __cplusplus
}
#endif
