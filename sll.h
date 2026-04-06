#ifndef SLL_H
#define SLL_H

#include "memory_utils.h"

typedef struct SLLNode {
    int value;
    struct SLLNode *next;
} SLLNode;

typedef struct {
    SLLNode *head;
} SLL;

static inline SLLNode *sll_createNode(int val) {
    SLLNode *n = checked_malloc<SLLNode>();
    n->value = val;
    n->next = nullptr;
    return n;
}

static inline void sll_pushFront(SLL *list, SLLNode *nd) {
    nd->next = list->head;
    list->head = nd;
}

static inline SLLNode *sll_popFront(SLL *list) {
    if (!list->head) return nullptr;
    SLLNode *top = list->head;
    list->head = top->next;
    top->next = nullptr;
    return top;
}

static inline void sll_pushBack(SLL *list, SLLNode *nd) {
    nd->next = nullptr;
    if (!list->head) {
        list->head = nd;
        return;
    }
    SLLNode *t = list->head;
    while (t->next) t = t->next;
    t->next = nd;
}

static inline SLLNode *sll_popBack(SLL *list) {
    if (!list->head) return nullptr;
    if (!list->head->next) {
        SLLNode *n = list->head;
        list->head = nullptr;
        return n;
    }
    SLLNode *t = list->head;
    while (t->next->next) t = t->next;
    SLLNode *back = t->next;
    t->next = nullptr;
    return back;
}

static inline SLLNode *sll_get(SLL *list, int pos) {
    SLLNode *t = list->head;
    for (int i = 0; i < pos && t; i++) t = t->next;
    return t;
}

static inline int sll_isEmpty(SLL *list) { return list->head == nullptr; }

#endif
