#include <stdlib.h>
#include <string.h>

#include "bst.h"
#include "comments.h"
#include "utils.h"

int insertTicket(struct Ticket **root, struct Ticket *node, int *outDepth) {
    if (root == NULL || node == NULL) {
        return ERR_INVALID;
    }
    node->left = NULL;
    node->right = NULL;

    if (*root == NULL) {
        *root = node;
        if (outDepth != NULL) {
            *outDepth = 1;
        }
        return OK;
    }

    struct Ticket *cur = *root;
    int depth = 1;
    for (;;) {
        if (node->id == cur->id) {
            return ERR_DUPLICATE;
        }
        depth++;
        if (node->id < cur->id) {
            if (cur->left == NULL) {
                cur->left = node;
                break;
            }
            cur = cur->left;
        } else {
            if (cur->right == NULL) {
                cur->right = node;
                break;
            }
            cur = cur->right;
        }
    }
    if (outDepth != NULL) {
        *outDepth = depth;
    }
    return OK;
}

struct Ticket *searchTicket(struct Ticket *root, int id) {
    struct Ticket *cur = root;
    while (cur != NULL) {
        if (id == cur->id) {
            return cur;
        }
        cur = (id < cur->id) ? cur->left : cur->right;
    }
    return NULL;
}

int countClosed(const struct Ticket *root) {
    if (root == NULL) {
        return 0;
    }
    int count = (strcmp(root->status, STATUS_CLOSED) == 0) ? 1 : 0;
    return count + countClosed(root->left) + countClosed(root->right);
}

void collectClosed(struct Ticket *root, struct ReportRow *rows, int *idx) {
    if (root == NULL || rows == NULL || idx == NULL) {
        return;
    }
    collectClosed(root->left, rows, idx);
    if (strcmp(root->status, STATUS_CLOSED) == 0) {
        long diff = root->closedAt - root->createdAt;
        rows[*idx].ticket = root;
        if (diff < 0) {
            rows[*idx].taken = 0;
            rows[*idx].negativeRaw = 1;
        } else {
            rows[*idx].taken = diff;
            rows[*idx].negativeRaw = 0;
        }
        (*idx)++;
    }
    collectClosed(root->right, rows, idx);
}

struct Ticket *buildBalanced(struct Ticket **arr, int lo, int hi) {
    if (arr == NULL || lo > hi) {
        return NULL;
    }
    int mid = lo + (hi - lo) / 2;
    struct Ticket *node = arr[mid];
    node->left = buildBalanced(arr, lo, mid - 1);
    node->right = buildBalanced(arr, mid + 1, hi);
    return node;
}

int floorLog2(int x) {
    int res = 0;
    while (x > 1) {
        x >>= 1;
        res++;
    }
    return res;
}

int shouldRebuild(int depth, int count) {
    if (count < BST_REBUILD_MIN_COUNT) {
        return 0;
    }
    int limit = 2 * (floorLog2(count + 1) + 1);
    return depth > limit;
}

int treeHeight(const struct Ticket *root) {
    if (root == NULL) {
        return 0;
    }
    int lh = treeHeight(root->left);
    int rh = treeHeight(root->right);
    return 1 + ((lh > rh) ? lh : rh);
}

static void fillInOrder(struct Ticket *node, struct Ticket **arr, int *idx, int cap) {
    if (node == NULL) {
        return;
    }
    fillInOrder(node->left, arr, idx, cap);
    if (*idx < cap) {
        arr[*idx] = node;
    }
    (*idx)++;
    fillInOrder(node->right, arr, idx, cap);
}

int rebuildBalanced(struct Ticket **root, int count) {
    if (root == NULL) {
        return ERR_INVALID;
    }
    if (*root == NULL || count < 2) {
        return OK;
    }
    struct Ticket **arr = (struct Ticket **)appMalloc((size_t)count * sizeof(struct Ticket *));
    if (arr == NULL) {
        return ERR_MEMORY; /* Tree stays valid, only temporarily deeper. */
    }
    int idx = 0;
    fillInOrder(*root, arr, &idx, count);
    if (idx != count) {
        free(arr);
        return ERR_INCONSISTENT;
    }
    for (int i = 0; i < count; i++) {
        arr[i]->left = NULL;
        arr[i]->right = NULL;
    }
    *root = buildBalanced(arr, 0, count - 1);
    free(arr);
    return OK;
}

void freeTree(struct Ticket *root) {
    if (root == NULL) {
        return;
    }
    freeTree(root->left);
    freeTree(root->right);
    freeComments(root);
    free(root);
}
