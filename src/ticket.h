#ifndef TICKET_H
#define TICKET_H

#include "app.h"


int raiseTicket(struct App *app, const char *customer, const char *problem,
                int priorityChoice, int *outId, int *outPosition);


int peekNextTicket(struct App *app, struct Ticket **outTicket);


int assignNextTicket(struct App *app, int expectedId, int staffId,
                     struct Ticket **outTicket);


int commentOnTicket(struct App *app, int ticketId, const char *text, int *outCount);


int closeTicket(struct App *app, int ticketId, long *outTaken);


int showTicket(const struct App *app, int ticketId);


void showWaiting(const struct App *app);


int resync(struct App *app);


void freeAppMemory(struct App *app);


int verifyInvariants(const struct App *app);

#endif 
