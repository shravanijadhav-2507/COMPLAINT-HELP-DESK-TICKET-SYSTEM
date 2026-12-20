#include <stdlib.h>

#include "queue.h"
#include "utils.h"

void initQueue(struct Queue *q) {
    if (q == NULL) {
        return;
    }
    q->front = NULL;
    q->rear = NULL;
}

struct QNode *newQNode(struct Ticket *t) {
    if (t == NULL) {
        return NULL;
    }
    struct QNode *node = (struct QNode *)appMalloc(sizeof(struct QNode));
    if (node == NULL) {
        return NULL;
    }
    node->ticket = t;
    node->next = NULL;
    return node;
}

void enqueueNode(struct Queue *q, struct QNode *node) {
    if (q == NULL || node == NULL) {
        return;
    }
    node->next = NULL;
    if (q->front == NULL) {
        q->front = node;
        q->rear = node;
    } else {
        q->rear->next = node;
        q->rear = node;
    }
}

int enqueue(struct Queue *q, struct Ticket *t) {
    if (q == NULL || t == NULL) {
        return ERR_INVALID;
    }
    struct QNode *node = newQNode(t);
    if (node == NULL) {
        return ERR_MEMORY;
    }
    enqueueNode(q, node);
    return OK;
}

struct Ticket *dequeue(struct Queue *q) {
    if (q == NULL || q->front == NULL) {
        return NULL;
    }
    struct QNode *node = q->front;
    struct Ticket *t = node->ticket;
    q->front = node->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }
    free(node);
    return t;
}

struct Ticket *queuePeek(const struct Queue *q) {
    if (q == NULL || q->front == NULL) {
        return NULL;
    }
    return q->front->ticket;
}

int queueIsEmpty(const struct Queue *q) {
    return (q == NULL || q->front == NULL);
}

int queueLength(const struct Queue *q) {
    int count = 0;
    if (q == NULL) {
        return 0;
    }
    const struct QNode *cur = q->front;
    while (cur != NULL) {
        count++;
        cur = cur->next;
    }
    return count;
}

int queuePositionOf(const struct Queue *q, int ticketId) {
    int pos = 1;
    if (q == NULL) {
        return 0;
    }
    const struct QNode *cur = q->front;
    while (cur != NULL) {
        if (cur->ticket != NULL && cur->ticket->id == ticketId) {
            return pos;
        }
        pos++;
        cur = cur->next;
    }
    return 0;
}

struct Queue *selectQueue(struct Queue *urgent, struct Queue *normal) {
    if (!queueIsEmpty(urgent)) {
        return urgent;
    }
    if (!queueIsEmpty(normal)) {
        return normal;
    }
    return NULL;
}

struct Ticket *nextTicket(struct Queue *urgent, struct Queue *normal) {
    struct Queue *target = selectQueue(urgent, normal);
    if (target == NULL) {
        return NULL;
    }
    return dequeue(target);
}

void freeQueue(struct Queue *q) {
    if (q == NULL) {
        return;
    }
    struct QNode *cur = q->front;
    while (cur != NULL) {
        struct QNode *next = cur->next;
        free(cur);
        cur = next;
    }
    q->front = NULL;
    q->rear = NULL;
}
