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

struct Queue *selectQueue(struct Queue *urgent, struct Queue *normal);


struct Ticket *nextTicket(struct Queue *urgent, struct Queue *normal);

void freeQueue(struct Queue *q);

#endif 
