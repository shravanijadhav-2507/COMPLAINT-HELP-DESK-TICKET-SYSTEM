#ifndef DB_H
#define DB_H

#include "app.h"

int dbConnect(struct App *app);

void dbDisconnect(struct App *app);

int dbLoadAll(struct App *app);


int dbInsertTicket(MYSQL *conn, const char *customer, const char *problem,
                   const char *priority, long createdAt, int *outId);


int dbAssignTicket(MYSQL *conn, int ticketId, int staffId);

int dbCloseTicket(MYSQL *conn, int ticketId, long closedAt);

int dbInsertComment(MYSQL *conn, int ticketId, const char *text, const char *timeStr);

int dbLastErrorWasConnectionLoss(MYSQL *conn);

int dbReconnect(struct App *app);

#endif 
