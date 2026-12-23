#ifndef ABS_STRICT_ENVIRONMENT_H
#define ABS_STRICT_ENVIRONMENT_H

/* Loading a DSO with gradual underflow says nothing about the caller or an
   already running OpenMP worker. Refuse evidence before doing arithmetic in
   a flushing environment. Never change the caller's control bits here. */
#if defined(__x86_64__) || defined(__i386__)
#include <xmmintrin.h>
static inline int bs_gradual_underflow(void) {
    return (_mm_getcsr() & ((1u << 15) | (1u << 6))) == 0; /* FTZ, DAZ */
}
#elif defined(__aarch64__)
static inline int bs_gradual_underflow(void) {
    unsigned long control;
    __asm__ volatile("mrs %0, fpcr" : "=r"(control));
    /* FZ, AH (alternate handling), FIZ. Unimplemented fields read as 0. */
    return (control & ((1ul << 24) | 3ul)) == 0;
}
#else
#error Unsupported floating-point environment
#endif

#endif
