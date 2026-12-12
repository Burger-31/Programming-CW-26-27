/* benchmark.h */
#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "types.h"

int linear_scan(const Collection *col, char terms[][MAX_TERM_LEN],
                int term_count, SearchResult *out);
int dedupe_terms(char terms[][MAX_TERM_LEN], int n);
int run_benchmark(const Collection *col, const Index *idx, int has_index,
                  double build_ms, const char *query_file,
                  int repeats, int top_k);

#endif
