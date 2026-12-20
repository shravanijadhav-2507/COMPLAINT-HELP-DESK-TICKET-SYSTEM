#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "db.h"
#include "queue.h"
#include "report.h"
#include "staff.h"
#include "ticket.h"
#include "utils.h"

static void handleInconsistentOrLost(struct App *app, int rc) {
    if (rc == ERR_SQL && dbLastErrorWasConnectionLoss(app->conn)) {
        printf("Error: database connection lost. Attempting one reconnect...\n");
        if (dbReconnect(app) == OK && resync(app) == OK) {
            printf("Reconnected and reloaded. Please check the last action and repeat if needed.\n");
        } else {
            printf("Error: reconnect failed. Read-only features still work; please restart when MySQL is back.\n");
        }
    } else if (rc == ERR_INCONSISTENT) {
        printf("Error: data differs from the database. Reloading.\n");
        if (resync(app) != OK) {
            printf("Error: reload failed. Please restart the program.\n");
        }
    }
}

static void printStatusMessage(struct App *app, int rc, int ticketId) {
    switch (rc) {
        case OK:
            break;
        case ERR_NOT_FOUND:
            printf("Not found: ticket %d does not exist.\n", ticketId);
            break;
        case ERR_ALREADY_CLOSED:
            printf("Invalid: ticket %d is already closed.\n", ticketId);
            break;
        case ERR_NOT_ASSIGNED:
            printf("Invalid: ticket %d is still waiting. Assign it before closing.\n", ticketId);
            break;
        case ERR_QUEUES_EMPTY:
            printf("No tickets waiting.\n");
            break;
        case ERR_NO_SUCH_STAFF:
            printf("Invalid: no staff member with that ID.\n");
            break;
        case ERR_MEMORY:
            printf("Error: out of memory. Nothing was saved.\n");
            break;
        case ERR_INVALID:
            printf("Invalid: operation cancelled or input rejected.\n");
            break;
        case ERR_SQL:
            printf("Not saved: database error occurred. In-memory state is unchanged.\n");
            handleInconsistentOrLost(app, rc);
            break;
        case ERR_INCONSISTENT:
            handleInconsistentOrLost(app, rc);
            break;
        default:
            printf("Error: unexpected status (%d).\n", rc);
            break;
    }
}

static int handleRaise(struct App *app) {
    char customer[MAX_CUSTOMER_LEN + 1];
    char problem[MAX_PROBLEM_LEN + 1];
    int priorityChoice = 0;

    int rc = readText("Customer name: ", customer, MAX_CUSTOMER_LEN);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }
    rc = readText("Problem description: ", problem, MAX_PROBLEM_LEN);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }
    rc = readInt("Priority (1 = URGENT, 2 = NORMAL): ", 1, 2, &priorityChoice);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }

    int newId = 0;
    int pos = 0;
    rc = raiseTicket(app, customer, problem, priorityChoice, &newId, &pos);
    if (rc == OK) {
        const char *label = (priorityChoice == 1) ? PRIORITY_URGENT : PRIORITY_NORMAL;
        const char *qName = (priorityChoice == 1) ? "urgent" : "normal";
        printf("Ticket %d raised (%s) - position %d in the %s queue.\n",
               newId, label, pos, qName);
    } else {
        printStatusMessage(app, rc, 0);
    }
    return OK;
}

static int handleAssign(struct App *app) {
    struct Ticket *next = NULL;
    int rc = peekNextTicket(app, &next);
    if (rc == ERR_QUEUES_EMPTY) {
        printf("No tickets waiting.\n");
        return OK;
    }
    if (rc != OK) {
        printStatusMessage(app, rc, 0);
        return OK;
    }

    int expectedId = next->id;
    printf("\nNext ticket to assign:\n");
    printf("  ID       : %d\n", next->id);
    printf("  Customer : %s\n", next->customer);
    printf("  Problem  : %s\n", next->problem);
    printf("  Priority : %s\n", next->priority);
    printStaffList(app->staff, app->staffCount);

    int staffId = 0;
    for (int attempt = 0; attempt < MAX_INPUT_ATTEMPTS; attempt++) {
        rc = readIntOnce("Staff ID (0 to cancel): ", 0, INT_MAX, &staffId);
        if (rc == ERR_EOF) {
            return ERR_EOF;
        }
        if (rc != OK) {
            printf("Invalid: enter a valid staff ID or 0 to cancel.\n");
            continue;
        }
        if (staffId == 0) {
            printf("Assignment cancelled. Ticket remains queued.\n");
            return OK;
        }
        if (findStaff(app->staff, app->staffCount, staffId) == NULL) {
            printf("Invalid: no staff member with ID %d.\n", staffId);
            continue;
        }

        struct Ticket *assigned = NULL;
        rc = assignNextTicket(app, expectedId, staffId, &assigned);
        if (rc == OK) {
            const struct Staff *s = findStaff(app->staff, app->staffCount, staffId);
            printf("Ticket %d assigned to %s.\n",
                   assigned->id, (s != NULL) ? s->name : "staff");
        } else {
            printStatusMessage(app, rc, expectedId);
        }
        return OK;
    }

    printf("Cancelled after %d invalid attempts. Ticket remains queued.\n", MAX_INPUT_ATTEMPTS);
    return OK;
}

static int handleComment(struct App *app) {
    int ticketId = 0;
    int rc = readInt("Ticket ID: ", 1, INT_MAX, &ticketId);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }
    if (showTicket(app, ticketId) != OK) {
        printf("Not found: ticket %d does not exist.\n", ticketId);
        return OK;
    }

    char text[MAX_COMMENT_LEN + 1];
    rc = readText("Comment: ", text, MAX_COMMENT_LEN);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }

    int count = 0;
    rc = commentOnTicket(app, ticketId, text, &count);
    if (rc == OK) {
        printf("Comment added to ticket %d (%d comment(s)).\n", ticketId, count);
    } else {
        printStatusMessage(app, rc, ticketId);
    }
    return OK;
}

static int handleClose(struct App *app) {
    int ticketId = 0;
    int rc = readInt("Ticket ID to close: ", 1, INT_MAX, &ticketId);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }

    long taken = 0;
    rc = closeTicket(app, ticketId, &taken);
    if (rc == OK) {
        char durBuf[32];
        formatDuration(taken, durBuf, sizeof(durBuf));
        printf("Ticket %d closed. Time taken: %s.\n", ticketId, durBuf);
    } else {
        printStatusMessage(app, rc, ticketId);
    }
    return OK;
}

static int handleSearch(const struct App *app) {
    int ticketId = 0;
    int rc = readInt("Ticket ID to search: ", 1, INT_MAX, &ticketId);
    if (rc == ERR_EOF || rc != OK) {
        return rc;
    }
    if (showTicket(app, ticketId) != OK) {
        printf("Not found: ticket %d does not exist.\n", ticketId);
    }
    return OK;
}

static void printMenu(void) {
    printf("\n=== Help-desk Ticket System (Group 7) ===\n");
    printf("  1. Raise a ticket\n");
    printf("  2. Assign next ticket\n");
    printf("  3. Add a comment\n");
    printf("  4. Close a ticket\n");
    printf("  5. Search ticket by ID\n");
    printf("  6. Show waiting tickets\n");
    printf("  7. Closed-ticket report\n");
    printf("  0. Exit\n");
}

int main(void) {
    struct App app;
    memset(&app, 0, sizeof(app));
    initQueue(&app.urgent);
    initQueue(&app.normal);

    if (dbConnect(&app) != OK) {
        return 1;
    }
    if (dbLoadAll(&app) != OK) {
        freeAppMemory(&app);
        dbDisconnect(&app);
        return 1;
    }

    int running = 1;
    while (running) {
        printMenu();
        int choice = -1;
        int rc = readIntOnce("Choice: ", 0, 7, &choice);
        if (rc == ERR_EOF) {
            printf("\nEnd of input. Shutting down...\n");
            break;
        }
        if (rc != OK) {
            printf("Invalid choice.\n");
            continue;
        }

        int handlerRc = OK;
        switch (choice) {
            case 1: handlerRc = handleRaise(&app); break;
            case 2: handlerRc = handleAssign(&app); break;
            case 3: handlerRc = handleComment(&app); break;
            case 4: handlerRc = handleClose(&app); break;
            case 5: handlerRc = handleSearch(&app); break;
            case 6: showWaiting(&app); break;
            case 7: (void)report(app.root); break;
            case 0: running = 0; break;
            default: printf("Invalid choice.\n"); break;
        }

        if (handlerRc == ERR_EOF) {
            printf("\nEnd of input. Shutting down...\n");
            break;
        }
    }

    freeAppMemory(&app);
    dbDisconnect(&app);
    printf("Goodbye.\n");
    return 0;
}
