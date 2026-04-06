#ifndef DLL_H
#define DLL_H

#include "memory_utils.h"

typedef struct DLLNode {
    int value;
    struct DLLNode *prev;
    struct DLLNode *next;
} DLLNode;

typedef struct {
    DLLNode *head;
    DLLNode *tail;
} DLL;

static inline DLLNode *dll_createNode(int val) {
    DLLNode *n = checked_malloc<DLLNode>();
    n->value = val;
    n->prev = nullptr;
    n->next = nullptr;
    return n;
}

static inline void dll_pushFront(DLL *list, DLLNode *nd) {
    nd->prev = nullptr;
    nd->next = list->head;
    if (list->head) list->head->prev = nd;
    list->head = nd;
    if (!list->tail) list->tail = nd;
}

static inline DLLNode *dll_popFront(DLL *list) {
    if (!list->head) return nullptr;
    DLLNode *top = list->head;
    list->head = top->next;
    if (list->head) {
        list->head->prev = nullptr;
    } else {
        list->tail = nullptr;
    }
    top->next = nullptr;
    top->prev = nullptr;
    return top;
}

static inline void dll_pushBack(DLL *list, DLLNode *nd) {
    nd->next = nullptr;
    nd->prev = list->tail;
    if (list->tail) list->tail->next = nd;
    list->tail = nd;
    if (!list->head) list->head = nd;
}

static inline DLLNode *dll_popBack(DLL *list) {
    if (!list->tail) return nullptr;
    DLLNode *back = list->tail;
    list->tail = back->prev;
    if (list->tail) {
        list->tail->next = nullptr;
    } else {
        list->head = nullptr;
    }
    back->next = nullptr;
    back->prev = nullptr;
    return back;
}

static inline DLLNode *dll_get(DLL *list, int pos) {
    DLLNode *t = list->head;
    for (int i = 0; i < pos && t; i++) t = t->next;
    return t;
}

static inline int dll_isEmpty(DLL *list) { return list->head == nullptr; }

#endif
