#ifndef TREMAUX_H
#define TREMAUX_H

#include <cstring>

#include "dll.h"
#include "linkedlist.h"
#include "maze.h"
#include "psll.h"
#include "sll.h"

static int has_unvisited_neighbor(const Maze *m, int cell, const int *visited) {
    const int r = cell / m->cols;
    const int c = cell % m->cols;
    for (int d = 0; d < 4; d++) {
        if (mwall(m, r, c, d)) continue;
        const int nr = r + DR[d];
        const int nc = c + DC[d];
        if (!visited[nr * m->cols + nc]) return 1;
    }
    return 0;
}

int cache_tremaux(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int *vis = checked_calloc<int>(total);
    int count = 0;

    List path{};
    path.head = createNode(0);
    std::memset(&path.cache, 0, sizeof(path.cache));
    vis[0] = 1;

    while (path.head) {
        const int cur = path.head->value;
        ++count;
        if (cur == goal) break;

        const int r = cur / m->cols;
        const int c = cur % m->cols;
        int next = -1;
        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                next = np;
                break;
            }
        }

        if (next != -1) {
            vis[next] = 1;
            Node *nd = createNode(next);
            nd->next = path.head;
            path.head = nd;
            cacheOnPush_pub(&path.cache);
        } else {
            int junction_pos = -1;
            int scan = 1;
            Node *behind = nullptr;
            Node *candidate = nullptr;
            while (true) {
                traverseList_inline(&path, scan, &behind, &candidate);
                if (!candidate) break;
                if (has_unvisited_neighbor(m, candidate->value, vis)) {
                    junction_pos = scan;
                    break;
                }
                ++scan;
            }
            if (junction_pos == -1) break;

            for (int k = 0; k < junction_pos; k++) {
                Node *old = path.head;
                path.head = old->next;
                cacheOnPop_pub(&path.cache);
                std::free(old);
            }
        }
    }

    while (path.head) {
        Node *node = path.head;
        path.head = node->next;
        std::free(node);
    }
    std::free(vis);
    return count;
}

int psll_tremaux(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int *vis = checked_calloc<int>(total);
    int count = 0;
    Node *head = createNode(0);
    vis[0] = 1;

    while (head) {
        const int cur = head->value;
        ++count;
        if (cur == goal) break;

        const int r = cur / m->cols;
        const int c = cur % m->cols;
        int next = -1;
        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                next = np;
                break;
            }
        }

        if (next != -1) {
            vis[next] = 1;
            Node *nd = createNode(next);
            nd->next = head;
            head = nd;
        } else {
            int junction_pos = -1;
            for (int scan = 1;; scan++) {
                Node *behind = nullptr;
                Node *candidate = nullptr;
                psll_get_behind_current(head, scan, &behind, &candidate);
                if (!candidate) break;
                if (has_unvisited_neighbor(m, candidate->value, vis)) {
                    junction_pos = scan;
                    break;
                }
            }
            if (junction_pos == -1) break;

            for (int k = 0; k < junction_pos; k++) {
                Node *old = head;
                head = old->next;
                std::free(old);
            }
        }
    }

    while (head) {
        Node *node = head;
        head = node->next;
        std::free(node);
    }
    std::free(vis);
    return count;
}

int sll_tremaux(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int *vis = checked_calloc<int>(total);
    int count = 0;
    SLL path{nullptr};
    path.head = sll_createNode(0);
    vis[0] = 1;

    while (path.head) {
        const int cur = path.head->value;
        ++count;
        if (cur == goal) break;

        const int r = cur / m->cols;
        const int c = cur % m->cols;
        int next = -1;
        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                next = np;
                break;
            }
        }

        if (next != -1) {
            vis[next] = 1;
            SLLNode *nd = sll_createNode(next);
            nd->next = path.head;
            path.head = nd;
        } else {
            int junction_pos = -1;
            for (int scan = 1;; scan++) {
                SLLNode *candidate = sll_get(&path, scan);
                if (!candidate) break;
                if (has_unvisited_neighbor(m, candidate->value, vis)) {
                    junction_pos = scan;
                    break;
                }
            }
            if (junction_pos == -1) break;

            for (int k = 0; k < junction_pos; k++) {
                SLLNode *old = path.head;
                path.head = old->next;
                std::free(old);
            }
        }
    }

    while (path.head) {
        SLLNode *node = path.head;
        path.head = node->next;
        std::free(node);
    }
    std::free(vis);
    return count;
}

int dll_tremaux(const Maze *m) {
    const int total = m->rows * m->cols;
    const int goal = total - 1;
    int *vis = checked_calloc<int>(total);
    int count = 0;
    DLL path{nullptr, nullptr};
    dll_pushFront(&path, dll_createNode(0));
    vis[0] = 1;

    while (path.head) {
        const int cur = path.head->value;
        ++count;
        if (cur == goal) break;

        const int r = cur / m->cols;
        const int c = cur % m->cols;
        int next = -1;
        for (int d = 0; d < 4; d++) {
            if (mwall(m, r, c, d)) continue;
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            const int np = nr * m->cols + nc;
            if (!vis[np]) {
                next = np;
                break;
            }
        }

        if (next != -1) {
            vis[next] = 1;
            dll_pushFront(&path, dll_createNode(next));
        } else {
            int junction_pos = -1;
            for (int scan = 1;; scan++) {
                DLLNode *candidate = dll_get(&path, scan);
                if (!candidate) break;
                if (has_unvisited_neighbor(m, candidate->value, vis)) {
                    junction_pos = scan;
                    break;
                }
            }
            if (junction_pos == -1) break;

            for (int k = 0; k < junction_pos; k++) {
                std::free(dll_popFront(&path));
            }
        }
    }

    while (path.head) std::free(dll_popFront(&path));
    std::free(vis);
    return count;
}

#endif
