#ifndef COMMENTS_H
#define COMMENTS_H

#include "model.h"

/* Pre-allocates a comment node (no side effects). Returns NULL on failure. */
struct Comment *newComment(const char *text, const char *timeStr);

/* Links a pre-allocated comment node at the ticket's tail in O(1). */
void appendComment(struct Ticket *t, struct Comment *node);

/* Convenience wrapper (allocates and appends). Returns OK or ERR_MEMORY. */
int addComment(struct Ticket *t, const char *text, const char *timeStr);

/* Displays all comments for a ticket in written order (oldest first). */
void printComments(const struct Ticket *t);

/* Frees all comment nodes owned by ticket t and resets head/tail to NULL. */
void freeComments(struct Ticket *t);

#endif /* COMMENTS_H */
