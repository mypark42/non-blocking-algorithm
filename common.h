#ifndef COMMON_H

#include <stdbool.h>
#include <stdatomic.h>
#include <stdlib.h>

#define atomic_read(addr, order_type) \
	atomic_load_explicit(addr, memory_order_##order_type)
#define atomic_write(addr, val, order_type) \
	atomic_store_explicit(addr, val, memory_order_##order_type)
#define atomic_exchange(addr, val, order_type) \
	atomic_exchange_explicit(addr, val, memory_order_##order_type)

/**
 * @brief tie a release fence to the atomic variable.
 * @details `atomic_thread_fence` is applied to whole thread.
 *          To apply a release fence to `v` only, dummy read with release ordering is required.
 * @param[in] v the target atomic variable.
 */
static inline void atomic_release_fence(atomic_size_t *v)
{
	atomic_read(v, release);
}

/**
 * @brief tie a acquire fence to the atomic variable.
 * @details `atomic_thread_fence` is applied to whole thread.
 *          To apply a acquire fence to `v` only, dummy read with acquire ordering is required.
 * @param[in] v the target atomic variable.
 */
static inline void atomic_acquire_fence(atomic_size_t *v)
{
	atomic_read(v, acquire);
}

#endif