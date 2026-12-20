#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <errmsg.h>

#include "bst.h"
#include "comments.h"
#include "config.h"
#include "db.h"
#include "queue.h"
#include "staff.h"
#include "utils.h"

static int runQuery(MYSQL *conn, const char *sql) {
    if (conn == NULL || sql == NULL) {
        return ERR_INVALID;
    }
    if (mysql_query(conn, sql) != 0) {
        fprintf(stderr, "MySQL error: %s\n", mysql_error(conn));
        return ERR_SQL;
    }
    return OK;
}

static int buildSql(char *buf, size_t cap, const char *fmt, ...) {
    if (buf == NULL || cap == 0 || fmt == NULL) {
        return ERR_INVALID;
    }
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(buf, cap, fmt, args);
    va_end(args);

    if (n < 0 || (size_t)n >= cap) {
        return ERR_INVALID;
    }
    return OK;
}

static int escapeText(MYSQL *conn, const char *src, char *dst, size_t dstCap) {
    if (conn == NULL || src == NULL || dst == NULL) {
        return ERR_INVALID;
    }
    size_t len = strlen(src);
    if (dstCap < (2 * len + 1)) {
        return ERR_INVALID;
    }
    (void)mysql_real_escape_string(conn, dst, src, (unsigned long)len);
    return OK;
}

static int colToInt(const char *col) {
    if (col == NULL) {
        return 0;
    }
    errno = 0;
    char *end = NULL;
    long long v = strtoll(col, &end, 10);
    if (end == col || errno == ERANGE || v < INT_MIN || v > INT_MAX) {
        return 0;
    }
    return (int)v;
}

static long colToLong(const char *col) {
    if (col == NULL) {
        return 0;
    }
    errno = 0;
    char *end = NULL;
    long long v = strtoll(col, &end, 10);
    if (end == col || errno == ERANGE || v < LONG_MIN || v > LONG_MAX) {
        return 0;
    }
    return (long)v;
}

static int isValidPriority(const char *p) {
    return (p != NULL &&
            (strcmp(p, PRIORITY_URGENT) == 0 || strcmp(p, PRIORITY_NORMAL) == 0));
}

static int isValidStatus(const char *s) {
    return (s != NULL &&
            (strcmp(s, STATUS_OPEN) == 0 ||
             strcmp(s, STATUS_ASSIGNED) == 0 ||
             strcmp(s, STATUS_CLOSED) == 0));
}

int dbConnect(struct App *app) {
    if (app == NULL) {
        return ERR_INVALID;
    }
    app->conn = mysql_init(NULL);
    if (app->conn == NULL) {
        fprintf(stderr, "MySQL init failed (out of memory).\n");
        return ERR_SQL;
    }
    if (mysql_real_connect(app->conn, DB_HOST, DB_USER, DB_PASS, DB_NAME,
                           DB_PORT, NULL, 0) == NULL) {
        fprintf(stderr, "Connection failed: %s\n", mysql_error(app->conn));
        mysql_close(app->conn);
        app->conn = NULL;
        return ERR_SQL;
    }
    if (mysql_set_character_set(app->conn, "utf8mb4") != 0) {
        fprintf(stderr, "Failed to set utf8mb4: %s\n", mysql_error(app->conn));
        mysql_close(app->conn);
        app->conn = NULL;
        return ERR_SQL;
    }
    return OK;
}

void dbDisconnect(struct App *app) {
    if (app != NULL && app->conn != NULL) {
        mysql_close(app->conn);
        app->conn = NULL;
    }
    mysql_library_end();
}

int dbLastErrorWasConnectionLoss(MYSQL *conn) {
    if (conn == NULL) {
        return 1;
    }
    unsigned int err = mysql_errno(conn);
    return (err == CR_SERVER_GONE_ERROR || err == CR_SERVER_LOST);
}

int dbReconnect(struct App *app) {
    if (app == NULL) {
        return ERR_INVALID;
    }
    if (app->conn != NULL) {
        mysql_close(app->conn);
        app->conn = NULL;
    }
    return dbConnect(app);
}

static int dbLoadStaff(struct App *app) {
    int rc = runQuery(app->conn, "SELECT staff_id, name FROM staff ORDER BY staff_id");
    if (rc != OK) {
        return rc;
    }
    MYSQL_RES *res = mysql_store_result(app->conn);
    if (res == NULL) {
        fprintf(stderr, "Failed to store staff result: %s\n", mysql_error(app->conn));
        return ERR_SQL;
    }
    my_ulonglong rowCount = mysql_num_rows(res);
    if (rowCount > (my_ulonglong)INT_MAX) {
        mysql_free_result(res);
        return ERR_INVALID;
    }
    int count = (int)rowCount;
    struct Staff *arr = NULL;
    if (count > 0) {
        arr = (struct Staff *)appMalloc((size_t)count * sizeof(struct Staff));
        if (arr == NULL) {
            mysql_free_result(res);
            return ERR_MEMORY;
        }
    }

    int idx = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL && idx < count) {
        arr[idx].id = colToInt(row[0]);
        safeCopy(arr[idx].name, sizeof(arr[idx].name), (row[1] != NULL) ? row[1] : "");
        idx++;
    }
    mysql_free_result(res);

    app->staff = arr;
    app->staffCount = idx;
    return OK;
}

static int dbLoadTickets(struct App *app) {
    const char *sql =
        "SELECT ticket_id, customer_name, problem, priority, status, "
        "staff_id, created_at, closed_at "
        "FROM tickets ORDER BY ticket_id";
    int rc = runQuery(app->conn, sql);
    if (rc != OK) {
        return rc;
    }
    MYSQL_RES *res = mysql_store_result(app->conn);
    if (res == NULL) {
        fprintf(stderr, "Failed to store tickets result: %s\n", mysql_error(app->conn));
        return ERR_SQL;
    }
    my_ulonglong rowCount = mysql_num_rows(res);
    if (rowCount == 0) {
        mysql_free_result(res);
        app->root = NULL;
        app->ticketCount = 0;
        return OK;
    }
    if (rowCount > (my_ulonglong)INT_MAX) {
        mysql_free_result(res);
        return ERR_INVALID;
    }

    int count = (int)rowCount;
    struct Ticket **arr = (struct Ticket **)appMalloc((size_t)count * sizeof(struct Ticket *));
    if (arr == NULL) {
        mysql_free_result(res);
        return ERR_MEMORY;
    }

    int idx = 0;
    int loadErr = OK;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL && idx < count) {
        int id = colToInt(row[0]);
        const char *priority = (row[3] != NULL) ? row[3] : "";
        const char *status = (row[4] != NULL) ? row[4] : "";

        if (id <= 0 || !isValidPriority(priority) || !isValidStatus(status)) {
            fprintf(stderr, "Error: corrupt ticket row found (ticket_id=%d).\n", id);
            loadErr = ERR_INCONSISTENT;
            break;
        }

        struct Ticket *t = (struct Ticket *)appMalloc(sizeof(struct Ticket));
        if (t == NULL) {
            loadErr = ERR_MEMORY;
            break;
        }
        t->id = id;
        safeCopy(t->customer, sizeof(t->customer), (row[1] != NULL) ? row[1] : "");
        safeCopy(t->problem, sizeof(t->problem), (row[2] != NULL) ? row[2] : "");
        safeCopy(t->priority, sizeof(t->priority), priority);
        safeCopy(t->status, sizeof(t->status), status);
        t->staffId = colToInt(row[5]);
        t->createdAt = colToLong(row[6]);
        t->closedAt = colToLong(row[7]);
        t->head = NULL;
        t->tail = NULL;
        t->left = NULL;
        t->right = NULL;

        arr[idx++] = t;
    }
    mysql_free_result(res);

    if (loadErr != OK) {
        for (int i = 0; i < idx; i++) {
            free(arr[i]);
        }
        free(arr);
        return loadErr;
    }

    /* Tier 1 balanced BST build from ascending ticket_id rows. */
    app->root = buildBalanced(arr, 0, idx - 1);
    app->ticketCount = idx;

    /* Enqueue OPEN tickets in ascending ID order to restore FIFO queues. */
    for (int i = 0; i < idx; i++) {
        if (strcmp(arr[i]->status, STATUS_OPEN) == 0) {
            struct Queue *target = (strcmp(arr[i]->priority, PRIORITY_URGENT) == 0)
                                       ? &app->urgent
                                       : &app->normal;
            int eq = enqueue(target, arr[i]);
            if (eq != OK) {
                free(arr);
                freeQueue(&app->urgent);
                freeQueue(&app->normal);
                freeTree(app->root);
                app->root = NULL;
                app->ticketCount = 0;
                return eq;
            }
        }
    }

    free(arr);
    return OK;
}

static int dbLoadComments(struct App *app, int *outComments) {
    const char *sql =
        "SELECT ticket_id, `text`, created_at FROM comments ORDER BY comment_id";
    int rc = runQuery(app->conn, sql);
    if (rc != OK) {
        return rc;
    }
    MYSQL_RES *res = mysql_store_result(app->conn);
    if (res == NULL) {
        fprintf(stderr, "Failed to store comments result: %s\n", mysql_error(app->conn));
        return ERR_SQL;
    }

    int loaded = 0;
    int loadErr = OK;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)) != NULL) {
        int ticketId = colToInt(row[0]);
        struct Ticket *t = searchTicket(app->root, ticketId);
        if (t == NULL) {
            fprintf(stderr, "Warning: skipping comment for missing ticket %d.\n", ticketId);
            continue;
        }
        const char *text = (row[1] != NULL) ? row[1] : "";
        const char *timeStr = (row[2] != NULL) ? row[2] : "";
        int ac = addComment(t, text, timeStr);
        if (ac != OK) {
            loadErr = ac;
            break;
        }
        loaded++;
    }
    mysql_free_result(res);

    if (outComments != NULL) {
        *outComments = loaded;
    }
    return loadErr;
}

int dbLoadAll(struct App *app) {
    if (app == NULL) {
        return ERR_INVALID;
    }
    if (app->conn == NULL) {
        fprintf(stderr, "MySQL error: not connected to database.\n");
        return ERR_SQL;
    }
    initQueue(&app->urgent);
    initQueue(&app->normal);
    app->root = NULL;
    app->staff = NULL;
    app->staffCount = 0;
    app->ticketCount = 0;

    int rc = dbLoadStaff(app);
    if (rc != OK) {
        return rc;
    }
    rc = dbLoadTickets(app);
    if (rc != OK) {
        freeStaff(&app->staff, &app->staffCount);
        return rc;
    }
    int commentsLoaded = 0;
    rc = dbLoadComments(app, &commentsLoaded);
    if (rc != OK) {
        freeQueue(&app->urgent);
        freeQueue(&app->normal);
        freeTree(app->root);
        app->root = NULL;
        app->ticketCount = 0;
        freeStaff(&app->staff, &app->staffCount);
        return rc;
    }

    printf("Loaded %d ticket(s) (%d urgent waiting, %d normal waiting), %d comment(s), %d staff.\n",
           app->ticketCount,
           queueLength(&app->urgent),
           queueLength(&app->normal),
           commentsLoaded,
           app->staffCount);
    return OK;
}

int dbInsertTicket(MYSQL *conn, const char *customer, const char *problem,
                   const char *priority, long createdAt, int *outId) {
    if (conn == NULL) {
        fprintf(stderr, "MySQL error: not connected to database.\n");
        return ERR_SQL;
    }
    if (customer == NULL || problem == NULL ||
        priority == NULL || outId == NULL || !isValidPriority(priority)) {
        return ERR_INVALID;
    }

    char escCustomer[2 * MAX_CUSTOMER_LEN + 1];
    char escProblem[2 * MAX_PROBLEM_LEN + 1];
    if (escapeText(conn, customer, escCustomer, sizeof(escCustomer)) != OK ||
        escapeText(conn, problem, escProblem, sizeof(escProblem)) != OK) {
        return ERR_INVALID;
    }

    char sql[768];
    if (buildSql(sql, sizeof(sql),
                 "INSERT INTO tickets (customer_name, problem, priority, created_at) "
                 "VALUES ('%s', '%s', '%s', %ld)",
                 escCustomer, escProblem, priority, createdAt) != OK) {
        return ERR_INVALID;
    }

    int rc = runQuery(conn, sql);
    if (rc != OK) {
        return rc;
    }

    my_ulonglong insertId = mysql_insert_id(conn);
    if (insertId == 0 || insertId > (my_ulonglong)INT_MAX) {
        return ERR_INCONSISTENT;
    }
    *outId = (int)insertId;
    return OK;
}

int dbAssignTicket(MYSQL *conn, int ticketId, int staffId) {
    if (conn == NULL) {
        fprintf(stderr, "MySQL error: not connected to database.\n");
        return ERR_SQL;
    }
    if (ticketId <= 0 || staffId <= 0) {
        return ERR_INVALID;
    }

    char sql[160];
    if (buildSql(sql, sizeof(sql),
                 "UPDATE tickets SET status='%s', staff_id=%d WHERE ticket_id=%d",
                 STATUS_ASSIGNED, staffId, ticketId) != OK) {
        return ERR_INVALID;
    }

    int rc = runQuery(conn, sql);
    if (rc != OK) {
        return rc;
    }

    if (mysql_affected_rows(conn) != 1) {
        return ERR_INCONSISTENT;
    }
    return OK;
}

int dbCloseTicket(MYSQL *conn, int ticketId, long closedAt) {
    if (conn == NULL) {
        fprintf(stderr, "MySQL error: not connected to database.\n");
        return ERR_SQL;
    }
    if (ticketId <= 0 || closedAt <= 0) {
        return ERR_INVALID;
    }

    char sql[160];
    if (buildSql(sql, sizeof(sql),
                 "UPDATE tickets SET status='%s', closed_at=%ld WHERE ticket_id=%d",
                 STATUS_CLOSED, closedAt, ticketId) != OK) {
        return ERR_INVALID;
    }

    int rc = runQuery(conn, sql);
    if (rc != OK) {
        return rc;
    }

    if (mysql_affected_rows(conn) != 1) {
        return ERR_INCONSISTENT;
    }
    return OK;
}

int dbInsertComment(MYSQL *conn, int ticketId, const char *text, const char *timeStr) {
    if (conn == NULL) {
        fprintf(stderr, "MySQL error: not connected to database.\n");
        return ERR_SQL;
    }
    if (ticketId <= 0 || text == NULL || timeStr == NULL) {
        return ERR_INVALID;
    }

    char escText[2 * MAX_COMMENT_LEN + 1];
    char escTime[2 * MAX_TIME_STR + 1];
    if (escapeText(conn, text, escText, sizeof(escText)) != OK ||
        escapeText(conn, timeStr, escTime, sizeof(escTime)) != OK) {
        return ERR_INVALID;
    }

    char sql[640];
    if (buildSql(sql, sizeof(sql),
                 "INSERT INTO comments (ticket_id, `text`, created_at) "
                 "VALUES (%d, '%s', '%s')",
                 ticketId, escText, escTime) != OK) {
        return ERR_INVALID;
    }

    return runQuery(conn, sql);
}
