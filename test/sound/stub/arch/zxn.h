/* The Next's hardware does nothing in a test on a computer. */
#include <stdint.h>
#define ZXN_NEXTREG(r, v) ((void)0)
#define ZXN_NEXTREGA(r, v) ((void)(v))
#define ZXN_WRITE_MMU2(p) ((void)(p))
#define ZXN_READ_MMU2() 0
#define REG_TURBO_MODE 7
