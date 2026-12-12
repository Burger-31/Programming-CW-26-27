/* report.c */
#include "report.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void result_free(SearchResult *rs) {
    if (rs == NULL) {
        return;
    }
    free(rs->items);
    rs->items = NULL;
    
}

const Document *find_document(const Collection *col, int doc_id) {
    if (col == NULL) {
        return NULL;
    }
    for (int i = 0; i < col->doc_count; i++) {
        if (col->docs[i].id == doc_id) {
            return &col->docs[i];
        }
    }
    return NULL;
}

static int total_terms(const Collection *col) {
    int total = 0;
    for (int i = 0; col != NULL && i < col->doc_count; i++) {
        total += col->docs[i].term_count;
    }
    return total;
}

void print_results(const Collection *col, const SearchResult *rs, int top_k) {
    if (rs == NULL || rs->count == 0) {
        printf("No documents match.\n");
        return;
    }
   
    int n = rs->count < top_k ? rs->count : top_k;
    printf("%-6s %-24s %8s  %s\n", "Rank", "File", "Score", "Matched");
    for (int i = 0; i < n; i++) {
     
        const Document *doc = find_document(col, rs->items[i].doc_id);
        printf("%-6d %-24s %8d  %s\n", i + 1,
               doc != NULL ? doc->filename : "?",
               rs->items[i].score, rs->items[i].matched);
    }
}

int save_report(const char *path, const Collection *col, const Index *idx,
                int has_index, double build_ms, const char *query,
                const SearchResult *rs, int top_k) {
    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        printf("Cannot write %s\n", path);
        return 0;
    }

    fprintf(fp, "documents: %d\n", col != NULL ? col->doc_count : 0);
    fprintf(fp, "total_terms: %d\n", total_terms(col));
    if (has_index && idx != NULL) {
        fprintf(fp, "unique_terms: %d\n", idx->term_count);
        fprintf(fp, "postings: %d\n", idx->posting_count);
        fprintf(fp, "build_ms: %.3f\n", build_ms);
    }
    fprintf(fp, "\n");

    if (col != NULL) {
        fprintf(fp, "doc_id,filename,term_count\n");
        for (int i = 0; i < col->doc_count; i++) {
        
            fprintf(fp, "%d,%s,%d\n", col->docs[i].id,
                    col->docs[i].filename, col->docs[i].term_count);
        }
        fprintf(fp, "\n");
    }

    if (query != NULL && rs != NULL) {
      
        fprintf(fp, query);
        fprintf(fp, "\n");
        fprintf(fp, "rank,doc_id,filename,score,matched\n");
        
        int n = rs->count < 10 ? rs->count : 10;
        for (int i = 0; i < n; i++) {
            const Document *doc = find_document(col, rs->items[i].doc_id);
           
            fprintf(fp, "%d,%d,%s,%d,%s\n", i + 1, rs->items[i].doc_id,
                    doc != NULL ? doc->filename : "?",
                    rs->items[i].score, rs->items[i].matched);
        }
    }
    fclose(fp);
    printf("Wrote %s\n", path);
    (void)top_k;
    return 1;
}