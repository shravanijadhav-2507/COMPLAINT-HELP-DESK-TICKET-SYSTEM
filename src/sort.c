#include <stddef.h>

#include "sort.h"

static int beforeOrEqual(const struct ReportRow *a, const struct ReportRow *b) {
    if (a->taken != b->taken) {
        return a->taken < b->taken;
    }
    return a->ticket->id <= b->ticket->id;
}

static void mergeSortRange(struct ReportRow *rows, struct ReportRow *tmp, int lo, int hi) {
    if (lo >= hi) {
        return;
    }
    int mid = lo + (hi - lo) / 2;
    mergeSortRange(rows, tmp, lo, mid);
    mergeSortRange(rows, tmp, mid + 1, hi);

    int i = lo;
    int j = mid + 1;
    int k = lo;

    while (i <= mid && j <= hi) {
        if (beforeOrEqual(&rows[i], &rows[j])) {
            tmp[k++] = rows[i++];
        } else {
            tmp[k++] = rows[j++];
        }
    }
    while (i <= mid) {
        tmp[k++] = rows[i++];
    }
    while (j <= hi) {
        tmp[k++] = rows[j++];
    }
    for (int idx = lo; idx <= hi; idx++) {
        rows[idx] = tmp[idx];
    }
}

void mergeSortRows(struct ReportRow *rows, struct ReportRow *tmp, int n) {
    if (rows == NULL || tmp == NULL || n < 2) {
        return;
    }
    mergeSortRange(rows, tmp, 0, n - 1);
}
