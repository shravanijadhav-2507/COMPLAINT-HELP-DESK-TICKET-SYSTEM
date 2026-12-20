#include <stdio.h>
#include <stdlib.h>

#include "staff.h"

const struct Staff *findStaff(const struct Staff *staff, int count, int id) {
    if (staff == NULL || count <= 0 || id <= 0) {
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        if (staff[i].id == id) {
            return &staff[i];
        }
    }
    return NULL;
}

void printStaffList(const struct Staff *staff, int count) {
    printf("Available staff:\n");
    if (staff == NULL || count <= 0) {
        printf("  (none)\n");
        return;
    }
    for (int i = 0; i < count; i++) {
        printf("  %d. %s\n", staff[i].id, staff[i].name);
    }
}

void freeStaff(struct Staff **staff, int *count) {
    if (staff != NULL && *staff != NULL) {
        free(*staff);
        *staff = NULL;
    }
    if (count != NULL) {
        *count = 0;
    }
}
