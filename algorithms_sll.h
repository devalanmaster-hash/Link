#ifndef ALGORITHMS_SLL_H
#define ALGORITHMS_SLL_H

#include <climits>
#include <cstring>

#include "maze.h"
#include "sll.h"

int sll_dfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    SLL stack{nullptr};
    sll_pushFront(&stack, sll_createNode(0));
    vis[0] = 1;

    while (!sll_isEmpty(&stack)) {
        SLLNode *cur = sll_popFront(&stack);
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
                sll_pushFront(&stack, sll_createNode(np));
            }
        }
    }

    std::free(vis);
    return count;
}

int sll_bfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    SLL queue{nullptr};
    SLLNode *tail = nullptr;
    queue.head = tail = sll_createNode(0);
    vis[0] = 1;

    while (!sll_isEmpty(&queue)) {
        SLLNode *cur = sll_popFront(&queue);
        if (tail == cur) tail = nullptr;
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
                SLLNode *nd = sll_createNode(np);
                if (tail) {
                    tail->next = nd;
                    tail = nd;
                } else {
                    queue.head = tail = nd;
                }
            }
        }
    }

    std::free(vis);
    return count;
}

static int sll_dls(const Maze *m, int *vis, int limit) {
    const int total = m->rows * m->cols;
    std::memset(vis, 0, total * sizeof(int));
    int count = 0;
    SLL stack{nullptr};
    sll_pushFront(&stack, sll_createNode(0));
    sll_pushFront(&stack, sll_createNode(0));
    vis[0] = 1;

    while (!sll_isEmpty(&stack)) {
        SLLNode *pc = sll_popFront(&stack);
        SLLNode *dc = sll_popFront(&stack);
        const int pos = pc->value;
        const int depth = dc->value;
        const int r = pos / m->cols;
        const int c = pos % m->cols;
        ++count;
        std::free(pc);
        std::free(dc);

        if (depth >= limit) continue;

        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                vis[np] = 1;
                sll_pushFront(&stack, sll_createNode(depth + 1));
                sll_pushFront(&stack, sll_createNode(np));
            }
        }
    }

    return count;
}

int sll_iddfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int total_visits = 0;
    int *vis = checked_malloc<int>(total);
    const int max_depth = total < 500 ? total : 500;

    for (int limit = 0; limit <= max_depth; limit++) {
        total_visits += sll_dls(m, vis, limit);
        if (vis[goal]) break;
    }

    std::free(vis);
    return total_visits;
}

int sll_bibfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int count = 0;
    int *visF = checked_calloc<int>(total);
    int *visB = checked_calloc<int>(total);
    SLL fwd{nullptr};
    SLL bwd{nullptr};
    SLLNode *tailF = nullptr;
    SLLNode *tailB = nullptr;
    fwd.head = tailF = sll_createNode(0);
    bwd.head = tailB = sll_createNode(goal);
    visF[0] = 1;
    visB[goal] = 1;

    while (!sll_isEmpty(&fwd) && !sll_isEmpty(&bwd)) {
        SLLNode *cur = sll_popFront(&fwd);
        if (tailF == cur) tailF = nullptr;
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
                SLLNode *nd = sll_createNode(np);
                if (tailF) {
                    tailF->next = nd;
                    tailF = nd;
                } else {
                    fwd.head = tailF = nd;
                }
            }
        }

        if (visF[goal]) break;

        cur = sll_popFront(&bwd);
        if (tailB == cur) tailB = nullptr;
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
                SLLNode *nd = sll_createNode(np);
                if (tailB) {
                    tailB->next = nd;
                    tailB = nd;
                } else {
                    bwd.head = tailB = nd;
                }
            }
        }

        for (SLLNode *probe = fwd.head; probe; probe = probe->next) {
            if (visB[probe->value]) goto sll_bibfs_done;
        }
    }

sll_bibfs_done:
    while (!sll_isEmpty(&fwd)) std::free(sll_popFront(&fwd));
    while (!sll_isEmpty(&bwd)) std::free(sll_popFront(&bwd));
    std::free(visF);
    std::free(visB);
    return count;
}

int sll_gbfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    SLL open{nullptr};
    open.head = sll_createNode(0);
    vis[0] = 1;

    while (open.head) {
        SLLNode *best = open.head;
        SLLNode *bestPrev = nullptr;
        SLLNode *cur = open.head->next;
        SLLNode *prev = open.head;
        int bestH = heuristic(best->value / m->cols, best->value % m->cols, gr, gc);

        while (cur) {
            const int h = heuristic(cur->value / m->cols, cur->value % m->cols, gr, gc);
            if (h < bestH) {
                bestH = h;
                best = cur;
                bestPrev = prev;
            }
            prev = cur;
            cur = cur->next;
        }

        if (bestPrev) {
            bestPrev->next = best->next;
        } else {
            open.head = best->next;
        }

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
                SLLNode *nd = sll_createNode(np);
                nd->next = open.head;
                open.head = nd;
            }
        }
    }

    while (open.head) {
        SLLNode *node = open.head;
        open.head = node->next;
        std::free(node);
    }
    std::free(vis);
    return count;
}

int sll_astar(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    int *g = checked_malloc<int>(total);
    for (int i = 0; i < total; i++) g[i] = INT_MAX;
    g[0] = 0;
    SLL open{nullptr};
    open.head = sll_createNode(0);
    vis[0] = 1;

    while (open.head) {
        SLLNode *best = open.head;
        SLLNode *bestPrev = nullptr;
        SLLNode *cur = open.head->next;
        SLLNode *prev = open.head;
        int bestF = g[best->value] + heuristic(best->value / m->cols, best->value % m->cols, gr, gc);

        while (cur) {
            const int f = g[cur->value] + heuristic(cur->value / m->cols, cur->value % m->cols, gr, gc);
            if (f < bestF) {
                bestF = f;
                best = cur;
                bestPrev = prev;
            }
            prev = cur;
            cur = cur->next;
        }

        if (bestPrev) {
            bestPrev->next = best->next;
        } else {
            open.head = best->next;
        }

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
                    SLLNode *nd = sll_createNode(np);
                    nd->next = open.head;
                    open.head = nd;
                }
            }
        }
    }

    while (open.head) {
        SLLNode *node = open.head;
        open.head = node->next;
        std::free(node);
    }
    std::free(vis);
    std::free(g);
    return count;
}

#endif
