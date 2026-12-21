#ifndef MODEL_H
#define MODEL_H

#define MAX_CUSTOMER_LEN 49
#define MAX_PROBLEM_LEN  199
#define MAX_COMMENT_LEN  199
#define MAX_STAFF_NAME   49
#define MAX_TIME_STR     19

#define PRIORITY_URGENT "URGENT"
#define PRIORITY_NORMAL "NORMAL"

#define STATUS_OPEN     "OPEN"
#define STATUS_ASSIGNED "ASSIGNED"
#define STATUS_CLOSED   "CLOSED"

#define MAX_INPUT_ATTEMPTS 3

#define BST_REBUILD_MIN_COUNT 8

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

struct Comment {
    char text[200];
    char time[20];
    struct Comment *next;
};

struct Ticket {
    int id;
    char customer[50];
    char problem[200];
    char priority[7];              
    char status[9];                
    int staffId;                   
    long createdAt;
    long closedAt;                 
    struct Comment *head, *tail;   
    struct Ticket *left, *right;  
};

struct QNode {
    struct Ticket *ticket;         
    struct QNode *next;
};

struct Queue {
    struct QNode *front, *rear;
};


struct Staff {
    int id;
    char name[50];
};

struct ReportRow {
    struct Ticket *ticket;         
    long taken;                    
    int negativeRaw;               
};

#endif
