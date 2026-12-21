#ifndef APP_H
#define APP_H

#include <mysql.h>
#include "model.h"

struct App {
    MYSQL *conn;
    struct Ticket *root;
    struct Queue urgent;
    struct Queue normal;
    struct Staff *staff;
    int staffCount;
    int ticketCount;
};

#endif 
