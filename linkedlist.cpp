#include "linkedlist.h"

#ifndef NODECACHE_DISABLE_POSITIONAL_CACHE

static inline void invalidateCache(ListCache *cache) {
    ++cache->generation;
}

static inline void updateCache(ListCache *cache, int position, Node *behind, Node *current) {
    if (position < CACHE_THRESHOLD) return;
    const unsigned int vpos = static_cast<unsigned int>(position + cache->offset);
    const unsigned int slot = vpos & (CACHE_SIZE - 1);
    cache->entries[slot].position = vpos;
    cache->entries[slot].behind = behind;
    cache->entries[slot].current = current;
    cache->entries[slot].generation = cache->generation;
}

void invalidateCache_pub(ListCache *cache, int mutatedPosition) {
    (void)mutatedPosition;
    invalidateCache(cache);
}

void warmCache_pub(ListCache *cache, int position, Node *behind, Node *current) {
    updateCache(cache, position, behind, current);
}

void cacheOnPush_pub(ListCache *cache) {
    --cache->offset;
}

void cacheOnPop_pub(ListCache *cache) {
    const unsigned int stale_vpos = static_cast<unsigned int>(1 + cache->offset);
    const unsigned int stale_slot = stale_vpos & (CACHE_SIZE - 1);
    if (cache->entries[stale_slot].position == stale_vpos &&
        cache->entries[stale_slot].generation == cache->generation) {
        cache->entries[stale_slot].generation = cache->generation - 1u;
    }
    ++cache->offset;
}

static void traverseList(List *list, int position, Node **outBehind, Node **outCurrent) {
    if (position < 0) {
        *outBehind = nullptr;
        *outCurrent = nullptr;
        return;
    }

    NodeCacheEntry *hit = checkCache(&list->cache, position);
    if (hit) {
        *outBehind = hit->behind;
        *outCurrent = hit->current;
        return;
    }

    int best_floor = 0;
    Node *floor_node = list->head;

#ifndef NODECACHE_DISABLE_FASTPATH
    if (position > CACHE_THRESHOLD) {
        NodeCacheEntry *prev = checkCache(&list->cache, position - 1);
        if (prev && prev->current) {
            Node *behind = prev->current;
            Node *current = prev->current->next;
            *outBehind = behind;
            *outCurrent = current;
            updateCache(&list->cache, position, behind, current);
            return;
        }
    }
#endif

    for (int i = 0; i < CACHE_SIZE; i++) {
        NodeCacheEntry *entry = &list->cache.entries[i];
        if (entry->generation != list->cache.generation) continue;
        if (!entry->current) continue;
        const int physical_pos = static_cast<int>(
            static_cast<unsigned int>(entry->position) -
            static_cast<unsigned int>(list->cache.offset));
        if (physical_pos > 0 && physical_pos > best_floor && physical_pos < position) {
            best_floor = physical_pos;
            floor_node = entry->current;
        }
    }

    Node *current = floor_node;
    Node *behind = nullptr;
    for (int i = best_floor; i < position && current; i++) {
        behind = current;
        current = current->next;
    }

    *outBehind = behind;
    *outCurrent = current;
    updateCache(&list->cache, position, behind, current);
}

#else

void invalidateCache_pub(ListCache *cache, int mutatedPosition) {
    (void)cache;
    (void)mutatedPosition;
}

void warmCache_pub(ListCache *cache, int position, Node *behind, Node *current) {
    (void)cache;
    (void)position;
    (void)behind;
    (void)current;
}

void cacheOnPush_pub(ListCache *cache) {
    (void)cache;
}

void cacheOnPop_pub(ListCache *cache) {
    (void)cache;
}

static void traverseList(List *list, int position, Node **outBehind, Node **outCurrent) {
    if (position < 0) {
        *outBehind = nullptr;
        *outCurrent = nullptr;
        return;
    }

    Node *behind = nullptr;
    Node *current = list->head;
    for (int i = 0; i < position && current; i++) {
        behind = current;
        current = current->next;
    }
    *outBehind = behind;
    *outCurrent = current;
}

#endif

void traverseList_pub(List *list, int position, Node **outBehind, Node **outCurrent) {
    traverseList(list, position, outBehind, outCurrent);
}

void listInsert(List *list, int position, Node *nd) {
    if (!nd) return;

    if (position == 0) {
        cacheOnPush_pub(&list->cache);
        nd->next = list->head;
        list->head = nd;
        return;
    }

    invalidateCache_pub(&list->cache, position);

    Node *behind = nullptr;
    Node *current = nullptr;
    traverseList(list, position, &behind, &current);
    if (behind) {
        nd->next = current;
        behind->next = nd;
    }
}

void listDelete(List *list, int position) {
    if (position == 0 && list->head) {
        Node *temp = list->head;
        list->head = list->head->next;
        cacheOnPop_pub(&list->cache);
        std::free(temp);
        return;
    }

    invalidateCache_pub(&list->cache, position);

    Node *behind = nullptr;
    Node *current = nullptr;
    traverseList(list, position, &behind, &current);
    if (behind && current) {
        behind->next = current->next;
        std::free(current);
    }
}

void listPrint(List *list) {
    for (Node *cur = list->head; cur; cur = cur->next) {
        std::printf("%d -> ", cur->value);
    }
    std::printf("NULL\n");
}

void enqueueFront(Deque *dq, Node *nd) {
    listInsert(&dq->list, 0, nd);
    if (!dq->tail) dq->tail = nd;
}

Node *dequeueBack(Deque *dq) {
    if (!dq->list.head) return nullptr;
    invalidateCache_pub(&dq->list.cache, -1);

    Node *curr = dq->list.head;
    if (!curr->next) {
        dq->list.head = nullptr;
        dq->tail = nullptr;
        return curr;
    }

    while (curr->next && curr->next != dq->tail) {
        curr = curr->next;
    }

    Node *ret = dq->tail;
    dq->tail = curr;
    dq->tail->next = nullptr;
    return ret;
}
