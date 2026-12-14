/* report.h */
#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>

#include "types.h"

void result_free(SearchResult *rs);
const Document *find_document(const Collection *col, int doc_id);
void print_results(const Collection *col, const SearchResult *rs, int top_k);
void write_quality(FILE *fp, const Collection *col, const SearchResult *rs,
                   char terms[][MAX_TERM_LEN], int nterms, int k);
int save_report(const char *path, const Collection *col, const Index *idx,
                int has_index, double build_ms, const char *query,
                const SearchResult *rs, int top_k);

#endif