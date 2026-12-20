#include <stdio.h>
#include <stdlib.h>

#include "comments.h"
#include "utils.h"

struct Comment *newComment(const char *text, const char *timeStr) {
    if (text == NULL || timeStr == NULL) {
        return NULL;
    }
    struct Comment *node = (struct Comment *)appMalloc(sizeof(struct Comment));
    if (node == NULL) {
        return NULL;
    }
    safeCopy(node->text, sizeof(node->text), text);
    safeCopy(node->time, sizeof(node->time), timeStr);
    node->next = NULL;
    return node;
}

void appendComment(struct Ticket *t, struct Comment *node) {
    if (t == NULL || node == NULL) {
        return;
    }
    node->next = NULL;
    if (t->head == NULL) {
        t->head = node;
        t->tail = node;
    } else {
        t->tail->next = node;
        t->tail = node;
    }
}

int addComment(struct Ticket *t, const char *text, const char *timeStr) {
    if (t == NULL || text == NULL || timeStr == NULL) {
        return ERR_INVALID;
    }
    struct Comment *node = newComment(text, timeStr);
    if (node == NULL) {
        return ERR_MEMORY;
    }
    appendComment(t, node);
    return OK;
}

void printComments(const struct Ticket *t) {
    if (t == NULL || t->head == NULL) {
        printf("  No comments\n");
        return;
    }
    int n = 1;
    const struct Comment *cur = t->head;
    while (cur != NULL) {
        printf("  %d. [%s] %s\n", n++, cur->time, cur->text);
        cur = cur->next;
    }
}

void freeComments(struct Ticket *t) {
    if (t == NULL) {
        return;
    }
    struct Comment *cur = t->head;
    while (cur != NULL) {
        struct Comment *next = cur->next;
        free(cur);
        cur = next;
    }
    t->head = NULL;
    t->tail = NULL;
}
