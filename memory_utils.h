#ifndef MEMORY_UTILS_H
#define MEMORY_UTILS_H

#include <cstdlib>
#include <limits>
#include <new>

template <typename T>
inline T *checked_malloc(std::size_t count = 1) {
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
        throw std::bad_alloc();
    }

    void *raw = std::malloc(sizeof(T) * count);
    if (!raw) {
        throw std::bad_alloc();
    }
    return static_cast<T *>(raw);
}

template <typename T>
inline T *checked_calloc(std::size_t count) {
    if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) {
        throw std::bad_alloc();
    }

    void *raw = std::calloc(count, sizeof(T));
    if (!raw) {
        throw std::bad_alloc();
    }
    return static_cast<T *>(raw);
}

#endif
