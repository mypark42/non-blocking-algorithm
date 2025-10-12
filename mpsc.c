#include "common.h"

struct mpsc_node {
	struct mpsc_node *next;
};

struct mpsc_q {
	struct mpsc_node inner_q[2];
	/* points the first node in out-queue. */
	struct mpsc_node *head;
	/* points the last node in in-queue. */
	_Atomic(struct mpsc_node *) tail;
};

static inline size_t outq_index(struct mpsc_q *q)
{
	return (q->head == &q->inner_q[1]); // 0 or 1
}

static inline size_t inq_index(struct mpsc_q *q)
{
	return !outq_index(q);
}

bool mpsc_q_enqueue(struct mpsc_q *q, struct mpsc_node *in)
{
	if (!q || !in)
		return false;

	struct mpsc_node *old = atomic_exchange(&q->tail, in, relaxed);

	old->next = in; // publish
	atomic_release_fence(&q->tail);

	return true;
}

static inline bool mpsc_q_empty(struct mpsc_q *q)
{
	atomic_acquire_fence(&q->tail);
	return q->inner_q[0].next == NULL && q->inner_q[1].next == NULL;
}

// TODO: fix
static void mpsc_q_swap(struct mpsc_q *q)
{
	struct mpsc_node *inq = &q->inner_q[inq_index(q)];
	struct mpsc_node *outq = q->head;

	atomic_write(&q->tail, outq, relaxed);
	q->head = inq;
}

bool mpsc_q_dequeue(struct mpsc_q *q, struct mpsc_node **out)
{
	if (!q || !out)
		return false;

	if (mpsc_q_empty(q))
		return false;

	struct mpsc_node *outq = q->head;
	if (outq->next == NULL) {
		mpsc_q_swap(q);
		outq = q->head;
	}

	struct mpsc_node *n = outq->next;
	outq->next = n->next;
	n->next = NULL;
	*out = n;

	atomic_release_fence(&q->tail);
	return true;
}

struct mpsc_q *mpsc_q_create()
{
	struct mpsc_q *q = malloc(sizeof(struct mpsc_q));
	if (!q)
		return NULL;

	q->inner_q[0].next = NULL;
	q->inner_q[1].next = NULL;
	q->head = &q->inner_q[0];
	atomic_write(&q->tail, &q->inner_q[1], relaxed);

	return q;
}

void mpsc_q_destroy(struct mpsc_q *q)
{
	struct mpsc_node *out = NULL;
	while (mpsc_q_dequeue(q, &out)) {
	}
	free(q);
}
