#include <stdio.h>
#include <stdlib.h>

#include "bst.h"
#include "report.h"
#include "sort.h"
#include "utils.h"

static void printRow(int rank, const struct ReportRow *row) {
    char durBuf[32];
    formatDuration(row->taken, durBuf, sizeof(durBuf));
    printf("  %-4d #%-5d %-25s %6ld s  (%s)%s\n",
           rank,
           row->ticket->id,
           row->ticket->customer,
           row->taken,
           durBuf,
           row->negativeRaw ? " [clamped]" : "");
}

int report(struct Ticket *root) {
    int n = countClosed(root);
    if (n == 0) {
        printf("No closed tickets.\n");
        return OK;
    }

    struct ReportRow *rows = (struct ReportRow *)appMalloc((size_t)n * sizeof(struct ReportRow));
    if (rows == NULL) {
        printf("Error: out of memory while building report.\n");
        return ERR_MEMORY;
    }
    struct ReportRow *tmp = (struct ReportRow *)appMalloc((size_t)n * sizeof(struct ReportRow));
    if (tmp == NULL) {
        free(rows);
        printf("Error: out of memory while building report.\n");
        return ERR_MEMORY;
    }

    int idx = 0;
    collectClosed(root, rows, &idx);
    mergeSortRows(rows, tmp, idx);

    printf("\n=== Closed Tickets Report (Fastest First) ===\n");
    printf("  %-4s %-6s %-25s %s\n", "Rank", "ID", "Customer", "Time Taken");
    long long total = 0;
    for (int i = 0; i < idx; i++) {
        printRow(i + 1, &rows[i]);
        total += rows[i].taken;
    }

    double avg = (double)total / (double)idx;
    char avgBuf[32];
    formatDuration((long)(avg + 0.5), avgBuf, sizeof(avgBuf));
    printf("Average resolution time: %.2f s (%s) across %d ticket(s).\n",
           avg, avgBuf, idx);

    free(tmp);
    free(rows);
    return OK;
}
