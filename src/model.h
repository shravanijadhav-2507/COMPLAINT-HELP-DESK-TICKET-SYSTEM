#ifndef MODEL_H
#define MODEL_H

/* Length limits (bytes, excluding null terminator). */
#define MAX_CUSTOMER_LEN 49
#define MAX_PROBLEM_LEN  199
#define MAX_COMMENT_LEN  199
#define MAX_STAFF_NAME   49
#define MAX_TIME_STR     19

/* Priority and status string constants matching the SQL schema. */
#define PRIORITY_URGENT "URGENT"
#define PRIORITY_NORMAL "NORMAL"

#define STATUS_OPEN     "OPEN"
#define STATUS_ASSIGNED "ASSIGNED"
#define STATUS_CLOSED   "CLOSED"

/* Input retry limit. */
#define MAX_INPUT_ATTEMPTS 3

/* Minimum ticket count before runtime BST rebuild checks trigger. */
#define BST_REBUILD_MIN_COUNT 8

/* Status codes shared across modules. */
enum Status {
    OK = 0,
    ERR_INVALID,
    ERR_NOT_FOUND,
    ERR_DUPLICATE,
    ERR_ALREADY_CLOSED,
    ERR_NOT_ASSIGNED,
    ERR_QUEUES_EMPTY,
    ERR_NO_SUCH_STAFF,
    ERR_MEMORY,
    ERR_SQL,
    ERR_INCONSISTENT,
    ERR_EOF
};

/* PDF core structures (p.24). */
struct Comment {
    char text[200];
    char time[20];
    struct Comment *next;
};

struct Ticket {
    int id;
    char customer[50];
    char problem[200];
    char priority[7];              /* "URGENT" or "NORMAL" */
    char status[9];                /* "OPEN", "ASSIGNED", or "CLOSED" */
    int staffId;                   /* 0 = not assigned (SQL NULL) */
    long createdAt;
    long closedAt;                 /* 0 = not closed (SQL NULL) */
    struct Comment *head, *tail;   /* comments, oldest first */
    struct Ticket *left, *right;   /* BST links */
};

struct QNode {
    struct Ticket *ticket;         /* non-owning pointer into the BST */
    struct QNode *next;
};

struct Queue {
    struct QNode *front, *rear;
};

/* Supporting structures. */
struct Staff {
    int id;
    char name[50];
};

struct ReportRow {
    struct Ticket *ticket;         /* non-owning pointer into the BST */
    long taken;                    /* closedAt - createdAt in seconds */
    int negativeRaw;               /* 1 if DB had closedAt < createdAt */
};

#endif /* MODEL_H */
