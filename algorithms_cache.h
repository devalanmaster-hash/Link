#ifndef ALGORITHMS_CACHE_H
#define ALGORITHMS_CACHE_H

#include <climits>
#include <cstring>

#include "linkedlist.h"
#include "maze.h"

static inline Stack cache_makeStack(void) {
    Stack s{};
    s.list.head = nullptr;
    std::memset(&s.list.cache, 0, sizeof(s.list.cache));
    return s;
}

static inline Deque cache_makeDeque(void) {
    Deque d{};
    d.list.head = nullptr;
    d.tail = nullptr;
    std::memset(&d.list.cache, 0, sizeof(d.list.cache));
    return d;
}

int cache_dfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    Stack stack = cache_makeStack();
    push(&stack, createNode(0));
    vis[0] = 1;

    while (!stackIsEmpty(&stack)) {
        Node *cur = pop(&stack);
        const int pos = cur->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(cur);

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                vis[np] = 1;
                push(&stack, createNode(np));
            }
        }
    }

    std::free(vis);
    return count;
}

int cache_bfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    Deque dq = cache_makeDeque();
    enqueueBack(&dq, createNode(0));
    vis[0] = 1;

    while (!dequeIsEmpty(&dq)) {
        Node *cur = dequeueFront(&dq);
        const int pos = cur->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(cur);

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                vis[np] = 1;
                enqueueBack(&dq, createNode(np));
            }
        }
    }

    std::free(vis);
    return count;
}

static int cache_dls(const Maze *m, int *vis, int limit) {
    const int total = m->rows * m->cols;
    std::memset(vis, 0, total * sizeof(int));
    int count = 0;
    Stack stack = cache_makeStack();
    push(&stack, createNode(0));
    push(&stack, createNode(0));
    vis[0] = 1;

    while (!stackIsEmpty(&stack)) {
        Node *pcur = pop(&stack);
        Node *dcur = pop(&stack);
        const int pos = pcur->value;
        const int depth = dcur->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(pcur);
        std::free(dcur);

        if (depth >= limit) continue;

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                vis[np] = 1;
                push(&stack, createNode(depth + 1));
                push(&stack, createNode(np));
            }
        }
    }

    return count;
}

int cache_iddfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int total_visits = 0;
    int *vis = checked_malloc<int>(total);
    const int max_depth = total < 500 ? total : 500;

    for (int limit = 0; limit <= max_depth; limit++) {
        total_visits += cache_dls(m, vis, limit);
        if (vis[goal]) break;
    }

    std::free(vis);
    return total_visits;
}

int cache_bibfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int count = 0;
    int *visF = checked_calloc<int>(total);
    int *visB = checked_calloc<int>(total);
    Deque fwd = cache_makeDeque();
    Deque bwd = cache_makeDeque();
    enqueueBack(&fwd, createNode(0));
    enqueueBack(&bwd, createNode(goal));
    visF[0] = 1;
    visB[goal] = 1;

    while (!dequeIsEmpty(&fwd) && !dequeIsEmpty(&bwd)) {
        Node *cur = dequeueFront(&fwd);
        int pos = cur->value;
        int r = pos / m->cols;
        int c = pos % m->cols;
        ++count;
        std::free(cur);

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!visF[np]) {
                visF[np] = 1;
                enqueueBack(&fwd, createNode(np));
            }
        }

        if (visF[goal]) break;

        cur = dequeueFront(&bwd);
        pos = cur->value;
        r = pos / m->cols;
        c = pos % m->cols;
        ++count;
        std::free(cur);

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!visB[np]) {
                visB[np] = 1;
                enqueueBack(&bwd, createNode(np));
            }
        }

        for (Node *probe = fwd.list.head; probe; probe = probe->next) {
            if (visB[probe->value]) goto cache_bibfs_done;
        }
    }

cache_bibfs_done:
    while (!dequeIsEmpty(&fwd)) {
        std::free(dequeueFront(&fwd));
    }
    while (!dequeIsEmpty(&bwd)) {
        std::free(dequeueFront(&bwd));
    }
    std::free(visF);
    std::free(visB);
    return count;
}

int cache_gbfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    List open{};
    open.head = createNode(0);
    std::memset(&open.cache, 0, sizeof(open.cache));
    vis[0] = 1;

    while (open.head) {
        Node *best = open.head;
        Node *bestPrev = nullptr;
        Node *cur = open.head->next;
        Node *prev = open.head;
        const int bhr = best->value / m->cols;
        const int bhc = best->value % m->cols;
        int bestH = heuristic(bhr, bhc, gr, gc);
        int bestPos = 0;
        int scanPos = 1;

        while (cur) {
            const int r = cur->value / m->cols;
            const int c = cur->value % m->cols;
            const int h = heuristic(r, c, gr, gc);
            if (h < bestH) {
                bestH = h;
                best = cur;
                bestPrev = prev;
                bestPos = scanPos;
            }
            prev = cur;
            cur = cur->next;
            ++scanPos;
        }

        if (bestPrev) {
            bestPrev->next = best->next;
        } else {
            open.head = best->next;
        }
        invalidateCache_pub(&open.cache, bestPos);

        const int pos = best->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(best);
        if (pos == total - 1) break;

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                vis[np] = 1;
                Node *nd = createNode(np);
                nd->next = open.head;
                open.head = nd;
            }
        }
    }

    while (open.head) {
        Node *n = open.head;
        open.head = n->next;
        std::free(n);
    }
    std::free(vis);
    return count;
}

int cache_astar(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    int *g = checked_malloc<int>(total);
    for (int i = 0; i < total; i++) g[i] = INT_MAX;
    g[0] = 0;

    List open{};
    open.head = createNode(0);
    std::memset(&open.cache, 0, sizeof(open.cache));
    vis[0] = 1;

    while (open.head) {
        Node *best = open.head;
        Node *bestPrev = nullptr;
        Node *cur = open.head->next;
        Node *prev = open.head;
        const int br = best->value / m->cols;
        const int bc = best->value % m->cols;
        int bestF = g[best->value] + heuristic(br, bc, gr, gc);
        int bestPos = 0;
        int scanPos = 1;

        while (cur) {
            const int r = cur->value / m->cols;
            const int c = cur->value % m->cols;
            const int f = g[cur->value] + heuristic(r, c, gr, gc);
            if (f < bestF) {
                bestF = f;
                best = cur;
                bestPrev = prev;
                bestPos = scanPos;
            }
            prev = cur;
            cur = cur->next;
            ++scanPos;
        }

        if (bestPrev) {
            bestPrev->next = best->next;
        } else {
            open.head = best->next;
        }
        invalidateCache_pub(&open.cache, bestPos);

        const int pos = best->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(best);
        if (pos == total - 1) break;

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            const int ng = g[pos] + 1;
            if (ng < g[np]) {
                g[np] = ng;
                if (!vis[np]) {
                    vis[np] = 1;
                    Node *nd = createNode(np);
                    nd->next = open.head;
                    open.head = nd;
                }
            }
        }
    }

    while (open.head) {
        Node *n = open.head;
        open.head = n->next;
        std::free(n);
    }
    std::free(vis);
    std::free(g);
    return count;
}

#endif
