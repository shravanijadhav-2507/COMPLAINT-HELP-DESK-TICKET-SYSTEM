#ifndef SORT_H
#define SORT_H

#include "model.h"

/* Stable hand-written merge sort ascending by taken, tie-broken by ticket id.
 * Caller supplies both rows[] and scratch tmp[] of length n. */
void mergeSortRows(struct ReportRow *rows, struct ReportRow *tmp, int n);

#endif /* SORT_H */
