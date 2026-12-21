#ifndef COMMENTS_H
#define COMMENTS_H

#include "model.h"

struct Comment *newComment(const char *text, const char *timeStr);

void appendComment(struct Ticket *t, struct Comment *node);

int addComment(struct Ticket *t, const char *text, const char *timeStr);

void printComments(const struct Ticket *t);

void freeComments(struct Ticket *t);

#endif 
