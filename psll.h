#ifndef PSLL_H
#define PSLL_H

#include "linkedlist.h"

static inline void psll_get_behind_current(Node *head, int position,
                                           Node **outBehind, Node **outCurrent) {
    if (position < 0) {
        *outBehind = nullptr;
        *outCurrent = nullptr;
        return;
    }

    Node *behind = nullptr;
    Node *current = head;
    for (int i = 0; i < position && current; i++) {
        behind = current;
        current = current->next;
    }

    *outBehind = behind;
    *outCurrent = current;
}

#endif
