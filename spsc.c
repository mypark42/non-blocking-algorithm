#include "common.h"

struct spsc_q {
	atomic_size_t head;
	atomic_size_t tail;
	size_t size;
	void **buffer;
};

struct spsc_q *spsc_q_create(size_t size)
{
	struct spsc_q *q = malloc(sizeof(struct spsc_q));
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

void spsc_q_destroy(struct spsc_q *q)
{
	if (q) {
		free(q->buffer);
		free(q);
	}
}

bool spsc_q_enqueue(struct spsc_q *q, void *data)
{
	size_t head = atomic_read(&q->head, relaxed);
	size_t tail = atomic_read(&q->tail, relaxed);
	size_t next = (head + 1) % q->size;

	if (next == tail) // full
		return false;

	q->buffer[head] = data;

	atomic_write(&q->head, next, release);
	return true;
}

bool spsc_q_dequeue(struct spsc_q *q, void **data)
{
	size_t head = atomic_read(&q->head, acquire);
	size_t tail = atomic_read(&q->tail, relaxed);
	size_t next = (tail + 1) % q->size;

	if (head == tail) // empty
		return false;

	*data = q->buffer[tail];

	atomic_write(&q->tail, next, relaxed);
	return true;
}