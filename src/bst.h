#ifndef BST_H
#define BST_H

#include "model.h"

/* Iterative BST insert. Sets *outDepth (1-based) if non-NULL.
 * Returns OK, ERR_INVALID, or ERR_DUPLICATE (without linking node). */
int insertTicket(struct Ticket **root, struct Ticket *node, int *outDepth);

/* Iterative BST lookup by ticket ID. O(h), O(n) worst case. */
struct Ticket *searchTicket(struct Ticket *root, int id);

/* Counts all CLOSED tickets in the BST (in-order). */
int countClosed(const struct Ticket *root);

/* Collects all CLOSED tickets into rows[] (in-order, ascending ID). */
void collectClosed(struct Ticket *root, struct ReportRow *rows, int *idx);

/* Builds a balanced BST from an array of Ticket pointers sorted by ascending id. */
struct Ticket *buildBalanced(struct Ticket **arr, int lo, int hi);

/* Computes floor(log2(x)) for x >= 1 (0 for x <= 1). */
int floorLog2(int x);

/* Returns 1 if depth exceeds 2 * (floorLog2(count + 1) + 1) for count >= BST_REBUILD_MIN_COUNT. */
int shouldRebuild(int depth, int count);

/* Returns height of the tree (0 for empty, 1 for single node). */
int treeHeight(const struct Ticket *root);

/* Rebuilds the BST by relinking existing nodes via recursive median insertion.
 * Nodes are NEVER reallocated, so Queue pointers remain valid.
 * Returns OK, ERR_MEMORY (tree stays valid, only deeper), or ERR_INCONSISTENT. */
int rebuildBalanced(struct Ticket **root, int count);

/* Frees all BST nodes and each ticket's comment list (post-order). */
void freeTree(struct Ticket *root);

#endif /* BST_H */
