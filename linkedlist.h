#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "memory_utils.h"

#ifndef CACHE_SIZE
#define CACHE_SIZE 8
#endif

static_assert((CACHE_SIZE & (CACHE_SIZE - 1)) == 0,
              "CACHE_SIZE must be a power of 2 (4, 8, 16, 32, 64, ...)");

#define CACHE_THRESHOLD 1

typedef struct Node {
    int value;
    struct Node *next;
} Node;

typedef struct {
    unsigned int position;
    Node *behind;
    Node *current;
    unsigned int generation;
} NodeCacheEntry;

typedef struct {
    NodeCacheEntry entries[CACHE_SIZE];
    unsigned int generation;
    int offset;
} ListCache;

#ifndef NODECACHE_DISABLE_POSITIONAL_CACHE
static inline NodeCacheEntry *checkCache(ListCache *cache, int position) {
    if (position < CACHE_THRESHOLD) return nullptr;
    unsigned int vpos = static_cast<unsigned int>(position + cache->offset);
    unsigned int slot = vpos & (CACHE_SIZE - 1);
    if (cache->entries[slot].generation == cache->generation &&
        cache->entries[slot].position == vpos) {
        return &cache->entries[slot];
    }
    return nullptr;
}
#endif

typedef struct {
    Node *head;
    ListCache cache;
} List;

typedef struct {
    List list;
} Stack;

typedef struct {
    List list;
    Node *tail;
} Deque;

void listInsert(List *list, int position, Node *nd);
void listDelete(List *list, int position);
void listPrint(List *list);
void traverseList_pub(List *list, int position, Node **outBehind, Node **outCurrent);

void invalidateCache_pub(ListCache *cache, int mutatedPosition);
void warmCache_pub(ListCache *cache, int position, Node *behind, Node *current);
void cacheOnPush_pub(ListCache *cache);
void cacheOnPop_pub(ListCache *cache);

static inline Node *createNode(int val) {
    Node *nd = checked_malloc<Node>();
    nd->value = val;
    nd->next = nullptr;
    return nd;
}

static inline void push(Stack *s, Node *nd) {
    s->list.cache.offset--;
    nd->next = s->list.head;
    s->list.head = nd;
}

static inline Node *pop(Stack *s) {
    if (!s->list.head) return nullptr;
    cacheOnPop_pub(&s->list.cache);
    Node *nd = s->list.head;
    s->list.head = nd->next;
    nd->next = nullptr;
    return nd;
}

static inline Node *peek(Stack *s) { return s->list.head; }
static inline int stackIsEmpty(Stack *s) { return s->list.head == nullptr; }

static inline void enqueueBack(Deque *dq, Node *nd) {
    nd->next = nullptr;
    if (!dq->list.head) {
        dq->list.head = dq->tail = nd;
    } else {
        dq->tail->next = nd;
        dq->tail = nd;
    }
}

static inline Node *dequeueFront(Deque *dq) {
    if (!dq->list.head) return nullptr;
    cacheOnPop_pub(&dq->list.cache);
    Node *nd = dq->list.head;
    dq->list.head = nd->next;
    if (!dq->list.head) dq->tail = nullptr;
    nd->next = nullptr;
    return nd;
}

static inline int dequeIsEmpty(Deque *dq) { return dq->list.head == nullptr; }

void enqueueFront(Deque *dq, Node *nd);
Node *dequeueBack(Deque *dq);

static inline void traverseList_inline(List *list, int position,
                                       Node **outBehind, Node **outCurrent) {
#ifndef NODECACHE_DISABLE_POSITIONAL_CACHE
    NodeCacheEntry *hit = checkCache(&list->cache, position);
    if (hit) {
        *outBehind = hit->behind;
        *outCurrent = hit->current;
        return;
    }
#endif
    traverseList_pub(list, position, outBehind, outCurrent);
}

#endif
