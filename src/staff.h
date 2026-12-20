#ifndef STAFF_H
#define STAFF_H

#include "model.h"

/* Linear search over cached staff array. Returns NULL if not found. */
const struct Staff *findStaff(const struct Staff *staff, int count, int id);

/* Prints available staff members (ID and name). */
void printStaffList(const struct Staff *staff, int count);

/* Frees the cached staff array and resets pointer/count. */
void freeStaff(struct Staff **staff, int *count);

#endif /* STAFF_H */
