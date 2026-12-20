#ifndef QUEUE_H
#define QUEUE_H

#include "model.h"

void initQueue(struct Queue *q);
struct QNode *newQNode(struct Ticket *t);
void enqueueNode(struct Queue *q, struct QNode *node);
int enqueue(struct Queue *q, struct Ticket *t);
struct Ticket *dequeue(struct Queue *q);
struct Ticket *queuePeek(const struct Queue *q);
int queueIsEmpty(const struct Queue *q);
int queueLength(const struct Queue *q);
int queuePositionOf(const struct Queue *q, int ticketId);

/* Returns &urgent if urgent is non-empty, else &normal if non-empty, else NULL. */
struct Queue *selectQueue(struct Queue *urgent, struct Queue *normal);

/* PDF FN-1 convenience: selects highest-priority non-empty queue and dequeues.
 * NOTE: W-2 (assignNextTicket) intentionally uses selectQueue + queuePeek +
 * SQL UPDATE + post-SQL queuePeek check + dequeue(targetQueue) for safety. */
struct Ticket *nextTicket(struct Queue *urgent, struct Queue *normal);

/* Frees all QNodes ONLY (never the pointed-to Ticket nodes). */
void freeQueue(struct Queue *q);

#endif /* QUEUE_H */
