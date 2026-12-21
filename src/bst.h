#ifndef BST_H
#define BST_H

#include "model.h"

int insertTicket(struct Ticket **root, struct Ticket *node, int *outDepth);

struct Ticket *searchTicket(struct Ticket *root, int id);

int countClosed(const struct Ticket *root);

void collectClosed(struct Ticket *root, struct ReportRow *rows, int *idx);

struct Ticket *buildBalanced(struct Ticket **arr, int lo, int hi);

int floorLog2(int x);

int shouldRebuild(int depth, int count);

int treeHeight(const struct Ticket *root);

int rebuildBalanced(struct Ticket **root, int count);

void freeTree(struct Ticket *root);

#endif 
