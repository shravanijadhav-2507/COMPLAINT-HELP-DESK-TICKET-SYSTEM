#ifndef TICKET_H
#define TICKET_H

#include "app.h"

/* W-1: Raises a ticket (Prepare -> Execute -> Commit -> balance check). */
int raiseTicket(struct App *app, const char *customer, const char *problem,
                int priorityChoice, int *outId, int *outPosition);

/* W-2 step 1: Peeks at the next waiting ticket without removing it. */
int peekNextTicket(struct App *app, struct Ticket **outTicket);

/* W-2 step 4-6: Validates exact queue, front ticket, expectedId, priority, status,
 * and staff; runs SQL UPDATE; verifies queuePeek(targetQueue) == t BEFORE dequeue;
 * dequeues from that exact queue and verifies returned pointer == t. */
int assignNextTicket(struct App *app, int expectedId, int staffId,
                     struct Ticket **outTicket);

/* W-3: Adds a comment to any existing ticket (OPEN, ASSIGNED, or CLOSED — AM-03). */
int commentOnTicket(struct App *app, int ticketId, const char *text, int *outCount);

/* W-4: Closes an ASSIGNED ticket only (OPEN -> ERR_NOT_ASSIGNED, AM-02). */
int closeTicket(struct App *app, int ticketId, long *outTaken);

/* W-5: Displays full ticket details and all comments (pure RAM, no SQL). */
int showTicket(const struct App *app, int ticketId);

/* W-6: Displays both waiting queues in FIFO order (pure RAM, no SQL). */
void showWaiting(const struct App *app);

/* Recovery: loads into a shadow App and swaps on success only. */
int resync(struct App *app);

/* Frees queues (first), tree (with comments), and staff array. Does NOT close MySQL. */
void freeAppMemory(struct App *app);

/* Debug/test invariant checker (§8.5). Returns OK or ERR_INCONSISTENT. */
int verifyInvariants(const struct App *app);

#endif /* TICKET_H */
