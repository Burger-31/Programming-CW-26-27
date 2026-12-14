#ifndef SEARCH_H
#define SEARCH_H

#include "index.h"

int search_index(const Index *idx, const Collection *col,
                 char terms[][MAX_TERM_LEN], int term_count,
                 SearchResult *out);

#endif
