#ifndef ALGORITHMS_DLL_H
#define ALGORITHMS_DLL_H

#include <climits>
#include <cstring>

#include "dll.h"
#include "maze.h"

int dll_dfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    DLL stack{nullptr, nullptr};
    dll_pushFront(&stack, dll_createNode(0));
    vis[0] = 1;

    while (!dll_isEmpty(&stack)) {
        DLLNode *cur = dll_popFront(&stack);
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
                dll_pushFront(&stack, dll_createNode(np));
            }
        }
    }

    std::free(vis);
    return count;
}

int dll_bfs(const Maze *m) {
    const int total = m->rows * m->cols;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    DLL queue{nullptr, nullptr};
    dll_pushBack(&queue, dll_createNode(0));
    vis[0] = 1;

    while (!dll_isEmpty(&queue)) {
        DLLNode *cur = dll_popFront(&queue);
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
                dll_pushBack(&queue, dll_createNode(np));
            }
        }
    }

    std::free(vis);
    return count;
}

static int dll_dls(const Maze *m, int *vis, int limit) {
    const int total = m->rows * m->cols;
    std::memset(vis, 0, total * sizeof(int));
    int count = 0;
    DLL stack{nullptr, nullptr};
    dll_pushFront(&stack, dll_createNode(0));
    dll_pushFront(&stack, dll_createNode(0));
    vis[0] = 1;

    while (!dll_isEmpty(&stack)) {
        DLLNode *pc = dll_popFront(&stack);
        DLLNode *dc = dll_popFront(&stack);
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
                dll_pushFront(&stack, dll_createNode(depth + 1));
                dll_pushFront(&stack, dll_createNode(np));
            }
        }
    }

    return count;
}

int dll_iddfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int total_visits = 0;
    int *vis = checked_malloc<int>(total);
    const int max_depth = total < 500 ? total : 500;

    for (int limit = 0; limit <= max_depth; limit++) {
        total_visits += dll_dls(m, vis, limit);
        if (vis[goal]) break;
    }

    std::free(vis);
    return total_visits;
}

int dll_bibfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int count = 0;
    int *visF = checked_calloc<int>(total);
    int *visB = checked_calloc<int>(total);
    DLL fwd{nullptr, nullptr};
    DLL bwd{nullptr, nullptr};
    dll_pushBack(&fwd, dll_createNode(0));
    dll_pushBack(&bwd, dll_createNode(goal));
    visF[0] = 1;
    visB[goal] = 1;

    while (!dll_isEmpty(&fwd) && !dll_isEmpty(&bwd)) {
        DLLNode *cur = dll_popFront(&fwd);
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
                dll_pushBack(&fwd, dll_createNode(np));
            }
        }

        if (visF[goal]) break;

        cur = dll_popFront(&bwd);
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
                dll_pushBack(&bwd, dll_createNode(np));
            }
        }

        for (DLLNode *probe = fwd.head; probe; probe = probe->next) {
            if (visB[probe->value]) goto dll_bibfs_done;
        }
    }

dll_bibfs_done:
    while (!dll_isEmpty(&fwd)) std::free(dll_popFront(&fwd));
    while (!dll_isEmpty(&bwd)) std::free(dll_popFront(&bwd));
    std::free(visF);
    std::free(visB);
    return count;
}

int dll_gbfs(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    DLL open{nullptr, nullptr};
    dll_pushFront(&open, dll_createNode(0));
    vis[0] = 1;

    while (!dll_isEmpty(&open)) {
        DLLNode *best = open.head;
        DLLNode *bestPrev = nullptr;
        DLLNode *cur = open.head->next;
        DLLNode *prev = open.head;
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
            if (best->next) {
                best->next->prev = bestPrev;
            } else {
                open.tail = bestPrev;
            }
        } else {
            open.head = best->next;
            if (open.head) {
                open.head->prev = nullptr;
            } else {
                open.tail = nullptr;
            }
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
                dll_pushFront(&open, dll_createNode(np));
            }
        }
    }

    while (!dll_isEmpty(&open)) std::free(dll_popFront(&open));
    std::free(vis);
    return count;
}

int dll_astar(const Maze *m) {
    const int total = m->rows * m->cols;
    const int gr = m->rows - 1;
    const int gc = m->cols - 1;
    int count = 0;
    int *vis = checked_calloc<int>(total);
    int *g = checked_malloc<int>(total);
    for (int i = 0; i < total; i++) g[i] = INT_MAX;
    g[0] = 0;
    DLL open{nullptr, nullptr};
    dll_pushFront(&open, dll_createNode(0));
    vis[0] = 1;

    while (!dll_isEmpty(&open)) {
        DLLNode *best = open.head;
        DLLNode *bestPrev = nullptr;
        DLLNode *cur = open.head->next;
        DLLNode *prev = open.head;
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
            if (best->next) {
                best->next->prev = bestPrev;
            } else {
                open.tail = bestPrev;
            }
        } else {
            open.head = best->next;
            if (open.head) {
                open.head->prev = nullptr;
            } else {
                open.tail = nullptr;
            }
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
                    dll_pushFront(&open, dll_createNode(np));
                }
            }
        }
    }

    while (!dll_isEmpty(&open)) std::free(dll_popFront(&open));
    std::free(vis);
    std::free(g);
    return count;
}

#endif
