#ifndef MAZE_H
#define MAZE_H

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <numeric>
#include <random>

#include "memory_utils.h"

#define NORTH 0
#define EAST 1
#define SOUTH 2
#define WEST 3

static constexpr int DR[] = {-1, 0, 1, 0};
static constexpr int DC[] = {0, 1, 0, -1};
static constexpr int OPP[] = {SOUTH, WEST, NORTH, EAST};

typedef struct {
    int rows;
    int cols;
    char *walls;
} Maze;

static inline int mwall(const Maze *m, int r, int c, int d) {
    return m->walls[(r * m->cols + c) * 4 + d];
}

static inline void msetWall(Maze *m, int r, int c, int d, int v) {
    m->walls[(r * m->cols + c) * 4 + d] = static_cast<char>(v);
}

static inline int inBounds(const Maze *m, int r, int c) {
    return r >= 0 && r < m->rows && c >= 0 && c < m->cols;
}

static inline Maze *maze_create(int rows, int cols) {
    Maze *m = checked_malloc<Maze>();
    m->rows = rows;
    m->cols = cols;
    m->walls = checked_malloc<char>(static_cast<std::size_t>(rows) * cols * 4U);
    std::memset(m->walls, 1, static_cast<std::size_t>(rows) * cols * 4U);
    return m;
}

static inline void maze_free(Maze *m) {
    std::free(m->walls);
    std::free(m);
}

static inline void maze_generate(Maze *m, int sr, int sc, unsigned int seed) {
    const int total = m->rows * m->cols;
    int *visited = checked_calloc<int>(total);
    int *stack = checked_malloc<int>(total);
    int top = 0;
    std::mt19937 rng(seed);

    visited[sr * m->cols + sc] = 1;
    stack[top++] = sr * m->cols + sc;

    while (top > 0) {
        const int cur = stack[top - 1];
        const int r = cur / m->cols;
        const int c = cur % m->cols;
        std::array<int, 4> dirs = {0, 1, 2, 3};
        std::shuffle(dirs.begin(), dirs.end(), rng);
        bool moved = false;

        for (int d : dirs) {
            const int nr = r + DR[d];
            const int nc = c + DC[d];
            if (inBounds(m, nr, nc) && !visited[nr * m->cols + nc]) {
                msetWall(m, r, c, d, 0);
                msetWall(m, nr, nc, OPP[d], 0);
                visited[nr * m->cols + nc] = 1;
                stack[top++] = nr * m->cols + nc;
                moved = true;
                break;
            }
        }

        if (!moved) {
            --top;
        }
    }

    std::free(visited);
    std::free(stack);
}

static inline int heuristic(int r, int c, int gr, int gc) {
    return std::abs(r - gr) + std::abs(c - gc);
}

#endif
