#ifndef DB_H
#define DB_H

#include "app.h"

/* Connects to MySQL using credentials in config.h and sets utf8mb4.
 * Returns OK or ERR_SQL (mysql_error already printed). */
int dbConnect(struct App *app);

/* Closes MySQL connection and calls mysql_library_end(). */
void dbDisconnect(struct App *app);

/* Loads staff, tickets (balanced BST + OPEN queues in ID order), and comments.
 * On failure, cleans up anything partially loaded into app and returns ERR_*. */
int dbLoadAll(struct App *app);

/* Writes a new ticket to MySQL and sets *outId to mysql_insert_id(conn).
 * Returns OK, ERR_INVALID (truncation), ERR_SQL, or ERR_INCONSISTENT (insert_id == 0). */
int dbInsertTicket(MYSQL *conn, const char *customer, const char *problem,
                   const char *priority, long createdAt, int *outId);

/* Updates ticket status to ASSIGNED with staff_id.
 * Returns OK, ERR_INVALID, ERR_SQL, or ERR_INCONSISTENT (affected_rows != 1). */
int dbAssignTicket(MYSQL *conn, int ticketId, int staffId);

/* Updates ticket status to CLOSED with closed_at.
 * Returns OK, ERR_INVALID, ERR_SQL, or ERR_INCONSISTENT (affected_rows != 1). */
int dbCloseTicket(MYSQL *conn, int ticketId, long closedAt);

/* Inserts a comment with an explicit formatted timestamp string.
 * Returns OK, ERR_INVALID, or ERR_SQL. */
int dbInsertComment(MYSQL *conn, int ticketId, const char *text, const char *timeStr);

/* Returns non-zero if the last MySQL error was CR_SERVER_GONE_ERROR (2006)
 * or CR_SERVER_LOST (2013). */
int dbLastErrorWasConnectionLoss(MYSQL *conn);

/* Attempts a single reconnect using config.h credentials. Returns OK or ERR_SQL. */
int dbReconnect(struct App *app);

#endif /* DB_H */
