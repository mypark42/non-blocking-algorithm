#include "common.h"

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

bool mpsc_q_enqueue(struct mpsc_q *q, void *data)
{
	size_t next =
		atomic_fetch_add_explicit(&q->head, 1, memory_order_relaxed);

	while (next >= atomic_read(&q->tail, acquire)) {
		sched_yield();
	}

	size_t index = next % q->size;
	q->buffer[index] = data;

	//release?
	return true;
}

static inline bool mpsc_q_empty(struct mpsc_q *q)
{
	return atomic_read(&q->head, relaxed) == atomic_read(&q->tail, relaxed);
}

bool mpsc_q_dequeue(struct mpsc_q *q, void **data)
{
	if (mpsc_q_empty(q))
		return false;
	size_t next = atomic_read(&q->tail, relaxed);
	size_t index = next * q->size;
	*data = q->buffer[index];
	atomic_write(&q->tail, next + 1, release);
	return true;
}
