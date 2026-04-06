#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "algorithms_cache.h"
#include "algorithms_dll.h"
#include "algorithms_sll.h"
#include "dll.h"
#include "maze.h"
#include "memory_utils.h"
#include "sll.h"
#include "tremaux.h"

#ifdef SWEEP
constexpr int RUNS = 4;
#else
constexpr int RUNS = 12;
#endif

struct AlgoResult {
    double cache_ms;
    double sll_ms;
    double dll_ms;
};

struct Tremaux4Result {
    double cache_ms;
    double psll_ms;
    double sll_ms;
    double dll_ms;
};

static void warm_allocator() {
    constexpr int NODES = 100000;
    void **ptrs = checked_malloc<void *>(NODES);
    for (int i = 0; i < NODES; i++) {
        ptrs[i] = checked_malloc<char>(24);
        std::memset(ptrs[i], 0, 24);
    }
    for (int i = 0; i < NODES; i++) std::free(ptrs[i]);
    std::free(ptrs);
}

static void flush_cpu_cache() {
    constexpr std::size_t SIZE = 16U * 1024U * 1024U;
    volatile char *buffer = checked_malloc<char>(SIZE);
    for (std::size_t i = 0; i < SIZE; i += 64U) buffer[i] = 1;
    std::free(const_cast<char *>(buffer));
}

template <typename Fn>
static double time_call_ms(Fn &&fn) {
    flush_cpu_cache();
    const auto start = std::chrono::steady_clock::now();
    fn();
    const auto end = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(end - start).count();
}

static AlgoResult bench3(
    int (*fy)(const Maze *), int (*fs)(const Maze *), int (*fd)(const Maze *),
    const Maze *m) {
    AlgoResult result{0.0, 0.0, 0.0};

    for (int i = 0; i < RUNS; i++) {
        const int order = i % 3;

        if (order == 0) {
            result.cache_ms += time_call_ms([&] { fy(m); });
            result.sll_ms += time_call_ms([&] { fs(m); });
            result.dll_ms += time_call_ms([&] { fd(m); });
        } else if (order == 1) {
            result.sll_ms += time_call_ms([&] { fs(m); });
            result.dll_ms += time_call_ms([&] { fd(m); });
            result.cache_ms += time_call_ms([&] { fy(m); });
        } else {
            result.dll_ms += time_call_ms([&] { fd(m); });
            result.cache_ms += time_call_ms([&] { fy(m); });
            result.sll_ms += time_call_ms([&] { fs(m); });
        }
    }

    result.cache_ms /= RUNS;
    result.sll_ms /= RUNS;
    result.dll_ms /= RUNS;
    return result;
}

static Tremaux4Result bench4_tremaux(
    int (*fy)(const Maze *), int (*fpsll)(const Maze *), int (*fs)(const Maze *),
    int (*fd)(const Maze *), const Maze *m) {
    Tremaux4Result result{0.0, 0.0, 0.0, 0.0};

    for (int i = 0; i < RUNS; i++) {
        const int order = i % 4;
        if (order == 0) {
            result.cache_ms += time_call_ms([&] { fy(m); });
            result.psll_ms += time_call_ms([&] { fpsll(m); });
            result.sll_ms += time_call_ms([&] { fs(m); });
            result.dll_ms += time_call_ms([&] { fd(m); });
        } else if (order == 1) {
            result.psll_ms += time_call_ms([&] { fpsll(m); });
            result.sll_ms += time_call_ms([&] { fs(m); });
            result.dll_ms += time_call_ms([&] { fd(m); });
            result.cache_ms += time_call_ms([&] { fy(m); });
        } else if (order == 2) {
            result.sll_ms += time_call_ms([&] { fs(m); });
            result.dll_ms += time_call_ms([&] { fd(m); });
            result.cache_ms += time_call_ms([&] { fy(m); });
            result.psll_ms += time_call_ms([&] { fpsll(m); });
        } else {
            result.dll_ms += time_call_ms([&] { fd(m); });
            result.cache_ms += time_call_ms([&] { fy(m); });
            result.psll_ms += time_call_ms([&] { fpsll(m); });
            result.sll_ms += time_call_ms([&] { fs(m); });
        }
    }

    result.cache_ms /= RUNS;
    result.psll_ms /= RUNS;
    result.sll_ms /= RUNS;
    result.dll_ms /= RUNS;
    return result;
}

static void printHeader3(const char *title) {
    std::printf("\n  === %s\n", title);
    std::printf("  %-14s | %9s | %9s | %9s | Place\n",
                "Algorithm", "Node+cache", "SLLNode", "DLLNode");
    std::printf("  ------------------------------------------------------------------------------\n");
}

static void printRow3(const char *name, AlgoResult result) {
    const int beats_sll = result.cache_ms < result.sll_ms;
    const int beats_dll = result.cache_ms < result.dll_ms;
    const int rank = 1 + (result.cache_ms > result.sll_ms) + (result.cache_ms > result.dll_ms);

    char place[56];
    if (rank == 1 && beats_sll && beats_dll) {
        std::snprintf(place, sizeof(place), "1st * (beats SLLNode & DLLNode)");
    } else if (rank == 1) {
        std::snprintf(place, sizeof(place), "1st (tied)");
    } else if (rank == 2 && beats_sll) {
        std::snprintf(place, sizeof(place), "2nd (beats SLLNode)");
    } else if (rank == 2 && beats_dll) {
        std::snprintf(place, sizeof(place), "2nd (beats DLLNode)");
    } else if (rank == 2) {
        std::snprintf(place, sizeof(place), "2nd");
    } else {
        std::snprintf(place, sizeof(place), "3rd");
    }

    std::printf("  %-14s | %8.3fms | %8.3fms | %8.3fms | %s\n",
                name, result.cache_ms, result.sll_ms, result.dll_ms, place);
}

static void printFooter() {
    std::printf("  ------------------------------------------------------------------------------\n");
}

static void printHeaderTremaux4() {
    std::printf("\n  Tremaux cache-isolation breakdown\n");
    std::printf("  (same Node size across all four; only the cache differs between col 1 and col 2)\n");
    std::printf("  %-14s | %-11s | %-12s | %-9s | %-9s\n",
                "Variant", "Node+cache", "Node+nocache", "SLLNode", "DLLNode");
    std::printf("  ------------------------------------------------------------------------------\n");
}

static void printRowTremaux4(Tremaux4Result result) {
    std::printf("  %-14s | %9.3fms | %10.3fms | %8.3fms | %8.3fms\n",
                "Tremaux", result.cache_ms, result.psll_ms, result.sll_ms, result.dll_ms);
}

static void runTremaux(const char *label, int rows, int cols, unsigned int seed) {
    Maze *maze = maze_create(rows, cols);
    maze_generate(maze, 0, 0, seed);

    printHeader3(label);

#ifndef SWEEP
    printRow3("DFS", bench3(cache_dfs, sll_dfs, dll_dfs, maze));
    printRow3("BFS", bench3(cache_bfs, sll_bfs, dll_bfs, maze));
    printRow3("Greedy BFS", bench3(cache_gbfs, sll_gbfs, dll_gbfs, maze));
    printRow3("A*", bench3(cache_astar, sll_astar, dll_astar, maze));
    printFooter();
#endif

    printHeaderTremaux4();
    printRowTremaux4(bench4_tremaux(cache_tremaux, psll_tremaux, sll_tremaux, dll_tremaux, maze));
    printFooter();

    maze_free(maze);
}

int main() {
    warm_allocator();

#ifdef MAZE_SEED
    const unsigned int seed = static_cast<unsigned int>(MAZE_SEED);
#else
    const unsigned int seed = static_cast<unsigned int>(std::time(nullptr));
#endif

    std::printf("\n");
    std::printf("  =============================================================================\n");

#ifdef SWEEP
    std::printf("   CACHE_SIZE SWEEP: Tremaux only, LARGE 500x500, %d runs\n", RUNS);
    std::printf("   CACHE_SIZE = %d\n", CACHE_SIZE);
#else
#ifdef NODECACHE_DISABLE_POSITIONAL_CACHE
    std::printf("   MAZE BENCHMARK: Node (cache DISABLED) vs. SLLNode / DLLNode\n");
#elif defined(NODECACHE_DISABLE_FASTPATH)
    std::printf("   MAZE BENCHMARK: Node+cache (fast-path DISABLED) vs. Node+nocache / SLLNode / DLLNode\n");
#else
    std::printf("   MAZE BENCHMARK: Node+cache vs. Node+nocache / SLLNode / DLLNode\n");
#endif
    std::printf("   CACHE_SIZE = %d  |  Cold-Cache Protocol + Interleaved Run Order  |  %d runs\n",
                CACHE_SIZE, RUNS);
#endif

#ifdef MAZE_SEED
    std::printf("   MAZE_SEED = %u (fixed via compile definition)\n", seed);
#else
    std::printf("   MAZE_SEED = %u (from time(nullptr))\n", seed);
#endif

    std::printf("   sizeof(Node)=%zu  sizeof(SLLNode)=%zu  sizeof(DLLNode)=%zu\n",
                sizeof(Node), sizeof(SLLNode), sizeof(DLLNode));

#ifdef NODECACHE_DISABLE_POSITIONAL_CACHE
    std::printf("   NOTE: NODECACHE_DISABLE_POSITIONAL_CACHE is ENABLED\n");
#elif defined(NODECACHE_DISABLE_FASTPATH)
    std::printf("   NOTE: NODECACHE_DISABLE_FASTPATH is ENABLED\n");
#endif

#ifdef SWEEP
    std::printf("   1st * = Node+cache wins  |  All times are averages over %d interleaved runs\n", RUNS);
#elif defined(NODECACHE_DISABLE_POSITIONAL_CACHE)
    std::printf("   1st * = Node (cache disabled) wins  |  All times are averages over %d interleaved runs\n", RUNS);
#else
    std::printf("   1st * = Node+cache wins  |  All times are averages over %d interleaved runs\n", RUNS);
#endif

    std::printf("  =============================================================================\n");

#ifdef SWEEP
    runTremaux("LARGE   500x500  (250,000 cells)", 500, 500, seed);
#else
    runTremaux("SMALL   50x50    (2,500 cells)", 50, 50, seed);
    runTremaux("MEDIUM  200x200  (40,000 cells)", 200, 200, seed);
    runTremaux("LARGE   500x500  (250,000 cells)", 500, 500, seed);
#endif

    return 0;
}
