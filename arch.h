#ifndef ARCH_H
#define ARCH_H

/*
 * arch.h — compile-time and runtime platform identification.
 *
 * The one place that answers "what machine is this?" for the rest of
 * the system: CPU family, pointer width, endianness, OS family, and
 * which monotonic-clock backend clock.c is using.
 *
 * Infrastructure, not a registered module (the port.c / microkernel.c
 * precedent): there is no run_autonomous behavior to schedule, and
 * registering a no-op module would be a shell.
 *
 * This is the seed of the architecture abstraction layer that
 * code_generation needs before it can ever emit native code for a
 * specific target. Stage 1 of code_generation is
 * architecture-independent IR; arch records the target in program
 * metadata today so later stages inherit it.
 */

const char* arch_name(void);            /* "x86_64", "aarch64", "x86", "arm", "unknown" */
int arch_pointer_bits(void);            /* 32 or 64 */
int arch_is_little_endian(void);        /* runtime check: 1 little-endian, 0 big-endian */
const char* arch_os_family(void);       /* "windows", "posix", "unknown" */
const char* arch_clock_backend(void);   /* "clock_gettime", "qpc", "timespec_get" */

#endif
