#ifndef STAFF_H
#define STAFF_H

#include "model.h"


const struct Staff *findStaff(const struct Staff *staff, int count, int id);


void printStaffList(const struct Staff *staff, int count);


void freeStaff(struct Staff **staff, int *count);

#endif 
