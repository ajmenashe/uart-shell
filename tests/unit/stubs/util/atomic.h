/* Host stand-in for <util/atomic.h>: no interrupts on the host, so the block
 * just runs once. */
#ifndef STUB_UTIL_ATOMIC_H
#define STUB_UTIL_ATOMIC_H

#define ATOMIC_RESTORESTATE 0
#define ATOMIC_BLOCK(mode) for (int atomic_once_ = 1; atomic_once_; atomic_once_ = 0)

#endif
