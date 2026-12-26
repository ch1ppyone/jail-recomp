/* Synthetic code addresses shared by guest dispatch and kernel diagnostics. */
__thread uint32_t recomp_last_pc;
void plat_thread_guard(void) {}
static GuestFn guest_fns[32];
GuestFn guest_lookup(uint32_t a) {
    return a >= 0x1000 && a < 0x1000 + 32 * 4 ? guest_fns[(a - 0x1000) / 4] : 0;
}
GuestFn recomp_lookup(uint32_t a) { return guest_lookup(a); }
