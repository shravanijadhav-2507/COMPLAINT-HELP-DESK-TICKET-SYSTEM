#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "bst.h"
#include "comments.h"
#include "db.h"
#include "queue.h"
#include "staff.h"
#include "ticket.h"
#include "utils.h"

static const char *priorityToString(int priorityChoice) {
    if (priorityChoice == 1) {
        return PRIORITY_URGENT;
    }
    if (priorityChoice == 2) {
        return PRIORITY_NORMAL;
    }
    return NULL;
}

static const char *expectedPriorityForQueue(const struct App *app, const struct Queue *q) {
    if (q == &app->urgent) {
        return PRIORITY_URGENT;
    }
    if (q == &app->normal) {
        return PRIORITY_NORMAL;
    }
    return NULL;
}

static struct Ticket *makeTicketNode(void) {
    struct Ticket *t = (struct Ticket *)appMalloc(sizeof(struct Ticket));
    if (t == NULL) {
        return NULL;
    }
    t->id = 0;
    t->customer[0] = '\0';
    t->problem[0] = '\0';
    t->priority[0] = '\0';
    t->status[0] = '\0';
    t->staffId = 0;
    t->createdAt = 0;
    t->closedAt = 0;
    t->head = NULL;
    t->tail = NULL;
    t->left = NULL;
    t->right = NULL;
    return t;
}

int raiseTicket(struct App *app, const char *customer, const char *problem,
                int priorityChoice, int *outId, int *outPosition) {
    if (app == NULL || customer == NULL || problem == NULL) {
        return ERR_INVALID;
    }
    const char *priority = priorityToString(priorityChoice);
    if (priority == NULL) {
        return ERR_INVALID;
    }

    long createdAt = (long)time(NULL);

    /* Prepare: allocate both nodes BEFORE running SQL (D-02). */
    struct Ticket *node = makeTicketNode();
    if (node == NULL) {
        return ERR_MEMORY;
    }
    struct QNode *qnode = newQNode(node);
    if (qnode == NULL) {
        free(node);
        return ERR_MEMORY;
    }

    /* Execute: SQL first. */
    int newId = 0;
    int rc = dbInsertTicket(app->conn, customer, problem, priority, createdAt, &newId);
    if (rc != OK) {
        free(qnode);
        free(node);
        return rc;
    }

    /* Sanity check against duplicate ID before linking. */
    if (searchTicket(app->root, newId) != NULL) {
        free(qnode);
        free(node);
        return ERR_INCONSISTENT;
    }

    /* Commit: populate fields and link nodes (no malloc needed). */
    node->id = newId;
    safeCopy(node->customer, sizeof(node->customer), customer);
    safeCopy(node->problem, sizeof(node->problem), problem);
    safeCopy(node->priority, sizeof(node->priority), priority);
    safeCopy(node->status, sizeof(node->status), STATUS_OPEN);
    node->staffId = 0;
    node->createdAt = createdAt;
    node->closedAt = 0;

    int depth = 0;
    rc = insertTicket(&app->root, node, &depth);
    if (rc != OK) {
        free(qnode);
        free(node);
        return ERR_INCONSISTENT;
    }
    app->ticketCount++;

    struct Queue *target = (priorityChoice == 1) ? &app->urgent : &app->normal;
    enqueueNode(target, qnode);

    /* Tier 2 [R]: keep BST balanced after ascending AUTO_INCREMENT inserts. */
    if (shouldRebuild(depth, app->ticketCount)) {
        int rb = rebuildBalanced(&app->root, app->ticketCount);
        if (rb == ERR_INCONSISTENT) {
            return ERR_INCONSISTENT;
        }
        /* ERR_MEMORY is intentionally skipped: tree remains valid, only deeper. */
    }

    if (outId != NULL) {
        *outId = newId;
    }
    if (outPosition != NULL) {
        *outPosition = queueLength(target);
    }
    return OK;
}

int peekNextTicket(struct App *app, struct Ticket **outTicket) {
    if (app == NULL || outTicket == NULL) {
        return ERR_INVALID;
    }
    struct Queue *target = selectQueue(&app->urgent, &app->normal);
    if (target == NULL) {
        *outTicket = NULL;
        return ERR_QUEUES_EMPTY;
    }
    *outTicket = queuePeek(target);
    return (*outTicket != NULL) ? OK : ERR_QUEUES_EMPTY;
}

int assignNextTicket(struct App *app, int expectedId, int staffId,
                     struct Ticket **outTicket) {
    if (app == NULL || staffId <= 0) {
        return ERR_INVALID;
    }

    /* Prepare: validate exact target queue, front ticket, and invariants BEFORE SQL. */
    struct Queue *targetQueue = selectQueue(&app->urgent, &app->normal);
    if (targetQueue == NULL) {
        return ERR_QUEUES_EMPTY;
    }
    struct Ticket *t = queuePeek(targetQueue);
    if (t == NULL) {
        return ERR_QUEUES_EMPTY;
    }

    const char *expectedPrio = expectedPriorityForQueue(app, targetQueue);
    if (expectedPrio == NULL ||
        t->id != expectedId ||
        strcmp(t->status, STATUS_OPEN) != 0 ||
        strcmp(t->priority, expectedPrio) != 0) {
        return ERR_INCONSISTENT;
    }

    if (findStaff(app->staff, app->staffCount, staffId) == NULL) {
        return ERR_NO_SUCH_STAFF;
    }

    /* Execute: SQL first. */
    int rc = dbAssignTicket(app->conn, t->id, staffId);
    if (rc != OK) {
        return rc;
    }

    /* Commit (Issue 3 fix): verify front STILL matches t BEFORE dequeuing. */
    if (queuePeek(targetQueue) != t) {
        return ERR_INCONSISTENT;
    }
    struct Ticket *removed = dequeue(targetQueue);
    if (removed != t) {
        return ERR_INCONSISTENT;
    }

    safeCopy(t->status, sizeof(t->status), STATUS_ASSIGNED);
    t->staffId = staffId;

    if (outTicket != NULL) {
        *outTicket = t;
    }
    return OK;
}

int commentOnTicket(struct App *app, int ticketId, const char *text, int *outCount) {
    if (app == NULL || text == NULL || ticketId <= 0) {
        return ERR_INVALID;
    }

    /* Comments are allowed on any existing ticket (OPEN, ASSIGNED, CLOSED — AM-03). */
    struct Ticket *t = searchTicket(app->root, ticketId);
    if (t == NULL) {
        return ERR_NOT_FOUND;
    }

    char timeStr[20];
    nowString(timeStr);

    /* Prepare: pre-allocate comment node before SQL. */
    struct Comment *node = newComment(text, timeStr);
    if (node == NULL) {
        return ERR_MEMORY;
    }

    /* Execute: SQL first. */
    int rc = dbInsertComment(app->conn, t->id, text, timeStr);
    if (rc != OK) {
        free(node);
        return rc;
    }

    /* Commit: append at tail in O(1). */
    appendComment(t, node);

    if (outCount != NULL) {
        int count = 0;
        const struct Comment *cur = t->head;
        while (cur != NULL) {
            count++;
            cur = cur->next;
        }
        *outCount = count;
    }
    return OK;
}

int closeTicket(struct App *app, int ticketId, long *outTaken) {
    if (app == NULL || ticketId <= 0) {
        return ERR_INVALID;
    }

    struct Ticket *t = searchTicket(app->root, ticketId);
    if (t == NULL) {
        return ERR_NOT_FOUND;
    }
    if (strcmp(t->status, STATUS_CLOSED) == 0) {
        return ERR_ALREADY_CLOSED;
    }
    if (strcmp(t->status, STATUS_OPEN) == 0) {
        return ERR_NOT_ASSIGNED; /* AM-02 confirmed: must be ASSIGNED first. */
    }

    long now = (long)time(NULL);
    if (now < t->createdAt) {
        now = t->createdAt;
    }

    int rc = dbCloseTicket(app->conn, t->id, now);
    if (rc != OK) {
        return rc;
    }

    safeCopy(t->status, sizeof(t->status), STATUS_CLOSED);
    t->closedAt = now;

    if (outTaken != NULL) {
        *outTaken = now - t->createdAt;
    }
    return OK;
}

static void printTicketDetails(const struct App *app, const struct Ticket *t) {
    char createdBuf[24];
    char closedBuf[24];
    formatTime(t->createdAt, createdBuf, sizeof(createdBuf));
    formatTime(t->closedAt, closedBuf, sizeof(closedBuf));

    const char *staffName = "Not assigned";
    if (t->staffId > 0) {
        const struct Staff *s = findStaff(app->staff, app->staffCount, t->staffId);
        staffName = (s != NULL) ? s->name : "Unknown staff";
    }

    printf("\n--- Ticket #%d ---\n", t->id);
    printf("Customer : %s\n", t->customer);
    printf("Problem  : %s\n", t->problem);
    printf("Priority : %s\n", t->priority);
    printf("Status   : %s\n", t->status);
    printf("Staff    : %s\n", staffName);
    printf("Created  : %s\n", createdBuf);
    printf("Closed   : %s\n", (strcmp(t->status, STATUS_CLOSED) == 0) ? closedBuf : "-");
    printf("Comments :\n");
    printComments(t);
}

int showTicket(const struct App *app, int ticketId) {
    if (app == NULL || ticketId <= 0) {
        return ERR_INVALID;
    }
    const struct Ticket *t = searchTicket(app->root, ticketId);
    if (t == NULL) {
        return ERR_NOT_FOUND;
    }
    printTicketDetails(app, t);
    return OK;
}

static void printQueue(const char *heading, const struct Queue *q) {
    int count = queueLength(q);
    printf("\n%s (%d)\n", heading, count);
    if (count == 0) {
        printf("  (empty)\n");
        return;
    }
    int pos = 1;
    const struct QNode *cur = q->front;
    while (cur != NULL) {
        const struct Ticket *t = cur->ticket;
        char createdBuf[24];
        formatTime(t->createdAt, createdBuf, sizeof(createdBuf));
        printf("  %d. #%d | %s | %s | %s\n",
               pos++, t->id, t->customer, t->problem, createdBuf);
        cur = cur->next;
    }
}

void showWaiting(const struct App *app) {
    if (app == NULL) {
        return;
    }
    if (queueIsEmpty(&app->urgent) && queueIsEmpty(&app->normal)) {
        printf("No tickets waiting.\n");
        return;
    }
    printQueue("URGENT QUEUE", &app->urgent);
    printQueue("NORMAL QUEUE", &app->normal);
}

void freeAppMemory(struct App *app) {
    if (app == NULL) {
        return;
    }
    /* Shutdown order matters: queues first, then BST (with comments), then staff. */
    freeQueue(&app->urgent);
    freeQueue(&app->normal);
    freeTree(app->root);
    app->root = NULL;
    app->ticketCount = 0;
    freeStaff(&app->staff, &app->staffCount);
}

int resync(struct App *app) {
    if (app == NULL || app->conn == NULL) {
        return ERR_INVALID;
    }
    struct App shadow;
    memset(&shadow, 0, sizeof(shadow));
    shadow.conn = app->conn;

    int rc = dbLoadAll(&shadow);
    if (rc != OK) {
        /* Keep existing RAM structures unchanged on failed resync. */
        freeAppMemory(&shadow);
        return rc;
    }

    freeAppMemory(app);
    app->root = shadow.root;
    app->urgent = shadow.urgent;
    app->normal = shadow.normal;
    app->staff = shadow.staff;
    app->staffCount = shadow.staffCount;
    app->ticketCount = shadow.ticketCount;

    printf("Reloaded %d ticket(s) from the database.\n", app->ticketCount);
    return OK;
}

/* ---- Debug/test invariant verification (§8.5) ---- */

static int verifyBstNode(const struct App *app, const struct Ticket *node,
                         int hasMin, int minId, int hasMax, int maxId, int *outCount) {
    if (node == NULL) {
        return OK;
    }
    if ((hasMin && node->id <= minId) || (hasMax && node->id >= maxId)) {
        return ERR_INCONSISTENT;
    }
    int isOpen = (strcmp(node->status, STATUS_OPEN) == 0);
    int isAssigned = (strcmp(node->status, STATUS_ASSIGNED) == 0);
    int isClosed = (strcmp(node->status, STATUS_CLOSED) == 0);
    if (!isOpen && !isAssigned && !isClosed) {
        return ERR_INCONSISTENT;
    }
    if (isOpen && node->staffId != 0) {
        return ERR_INCONSISTENT;
    }
    if (!isOpen && findStaff(app->staff, app->staffCount, node->staffId) == NULL) {
        return ERR_INCONSISTENT;
    }
    if (isClosed && node->closedAt == 0) {
        return ERR_INCONSISTENT;
    }
    if (!isClosed && node->closedAt != 0) {
        return ERR_INCONSISTENT;
    }
    if (isOpen) {
        int inU = queuePositionOf(&app->urgent, node->id) > 0;
        int inN = queuePositionOf(&app->normal, node->id) > 0;
        int isUrg = (strcmp(node->priority, PRIORITY_URGENT) == 0);
        if ((isUrg && (!inU || inN)) || (!isUrg && (inU || !inN))) {
            return ERR_INCONSISTENT;
        }
    } else {
        if (queuePositionOf(&app->urgent, node->id) > 0 ||
            queuePositionOf(&app->normal, node->id) > 0) {
            return ERR_INCONSISTENT;
        }
    }
    (*outCount)++;
    if (verifyBstNode(app, node->left, hasMin, minId, 1, node->id, outCount) != OK) {
        return ERR_INCONSISTENT;
    }
    return verifyBstNode(app, node->right, 1, node->id, hasMax, maxId, outCount);
}

static int verifyQueue(const struct Queue *q, const char *expectedPrio) {
    int prevId = 0;
    const struct QNode *cur = q->front;
    const struct QNode *last = NULL;
    while (cur != NULL) {
        if (cur->ticket == NULL) {
            return ERR_INCONSISTENT;
        }
        if (strcmp(cur->ticket->status, STATUS_OPEN) != 0 ||
            strcmp(cur->ticket->priority, expectedPrio) != 0 ||
            cur->ticket->id <= prevId) {
            return ERR_INCONSISTENT;
        }
        prevId = cur->ticket->id;
        last = cur;
        cur = cur->next;
    }
    if (q->rear != last) {
        return ERR_INCONSISTENT;
    }
    return OK;
}

int verifyInvariants(const struct App *app) {
    if (app == NULL) {
        return ERR_INCONSISTENT;
    }
    if (verifyQueue(&app->urgent, PRIORITY_URGENT) != OK ||
        verifyQueue(&app->normal, PRIORITY_NORMAL) != OK) {
        return ERR_INCONSISTENT;
    }
    int count = 0;
    if (verifyBstNode(app, app->root, 0, 0, 0, 0, &count) != OK) {
        return ERR_INCONSISTENT;
    }
    return (count == app->ticketCount) ? OK : ERR_INCONSISTENT;
}
