#ifndef ABS_TEST_FP_CONTROL_H
#define ABS_TEST_FP_CONTROL_H

#if defined(__x86_64__) || defined(__i386__)
#include <xmmintrin.h>
static inline unsigned long fp_control(void) { return _mm_getcsr(); }
static inline void set_fp_control(unsigned long v) { _mm_setcsr((unsigned)v); }
static const unsigned long flush_modes[] = {1ul << 15, 1ul << 6};
#elif defined(__aarch64__)
static inline unsigned long fp_control(void) {
    unsigned long v;
    __asm__ volatile("mrs %0, fpcr" : "=r"(v));
    return v;
}
static inline void set_fp_control(unsigned long v) {
    __asm__ volatile("msr fpcr, %0" :: "r"(v) : "memory");
}
/* FZ is mandatory. AH and FIZ may be read-only zero. */
static const unsigned long flush_modes[] = {1ul << 24, 2ul, 1ul};
#endif

#endif
