#ifndef APP_H
#define APP_H

#include <mysql.h>
#include "model.h"

/* Single runtime state container passed by pointer (no mutable globals). */
struct App {
    MYSQL *conn;
    struct Ticket *root;
    struct Queue urgent;
    struct Queue normal;
    struct Staff *staff;
    int staffCount;
    int ticketCount;
};

#endif /* APP_H */
