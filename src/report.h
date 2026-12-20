#ifndef REPORT_H
#define REPORT_H

#include "model.h"

/* W-7: Collects CLOSED tickets, sorts ascending by time taken via merge sort,
 * prints fastest first and average resolution time. Read-only, no SQL. */
int report(struct Ticket *root);

#endif /* REPORT_H */
