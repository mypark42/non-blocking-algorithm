#include "common.h"

struct mpsc_node {
	atomic_size_t next;
};

struct mpsc_q {
	atomic_size_t head;
	atomic_size_t tail;
	size_t size;
	void **buffer;
};

struct mpsc_q *mpsc_q_create(size_t size)
{
	struct mpsc_q *q = malloc(sizeof(struct mpsc_q));
	if (!q)
		return NULL;

	q->buffer = malloc(sizeof(void *) * size);
	if (!q->buffer) {
		free(q);
		return NULL;
	}

	q->size = size;
	atomic_init(&q->head, 0);
	atomic_init(&q->tail, 0);

	return q;
}

void mpsc_q_destroy(struct mpsc_q *q)
{
	if (q) {
		free(q->buffer);
		free(q);
	}
}

bool mpsc_q_enqueue(struct mpsc_q *q, struct mpsc_node *in)
{
	struct mpsc_node *old = atomic_exchange_explicit(&q->tail, in, memory_order_relaxed); //?
	atomic_size_t *addr = old ? &old->next : &q->head;

	atomic_write(addr, in, relaxed);

	return true;
}

bool mpsc_q_dequeue(struct mpsc_q *q, struct mpsc_node **out)
{
	struct list_head *old = atomic_read(&q->head, relaxed);

	if (!head) // empty
		return false;

	*out = old;

	atomic_write(&q->head, old->next, relaxed);
	atomic_compare_exchange_strong_explicit(&q->tail, old, NULL, memory_order_relaxed);
	return true;
}
