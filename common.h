#ifndef COMMON_H

#include <stdbool.h>
#include <stdatomic.h>
#include <stdlib.h>

#define atomic_read(addr, order) atomic_load_explicit(addr, memory_order_##order)
#define atomic_write(addr, val, order) atomic_store_explicit(addr, val, memory_order_##order)

#endif