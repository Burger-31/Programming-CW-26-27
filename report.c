/* report.c */
#include "report.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void result_free(SearchResult *rs) {
    if (rs == NULL) {
        return;
    }
    free(rs->items);
    rs->items = NULL;
    rs->count = 0;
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
    printf("%-6s %-6s %-32s %8s  %s\n", "Rank", "ID", "Path", "Score", "Matched");
    for (int i = 0; i < n; i++) {
        const Document *doc = find_document(col, rs->items[i].doc_id);
        printf("%-6d %-6d %-32s %8d  %s\n", i + 1,
               doc != NULL ? doc->id : rs->items[i].doc_id,
               doc != NULL ? doc->filepath : "?",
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
        fprintf(fp, "query: %s\n", query);
        fprintf(fp, "rank,doc_id,filename,path,score,matched\n");
        int n = rs->count < top_k ? rs->count : top_k;
        for (int i = 0; i < n; i++) {
            const Document *doc = find_document(col, rs->items[i].doc_id);
            fprintf(fp, "%d,%d,%s,%s,%d,%s\n", i + 1, rs->items[i].doc_id,
                    doc != NULL ? doc->filename : "?",
                    doc != NULL ? doc->filepath : "?",
                    rs->items[i].score, rs->items[i].matched);
        }
    }
    fclose(fp);
    printf("Wrote %s\n", path);
    return 1;
}

static int component_equals(const char *start, int length, const char *term) {
    int i = 0;
    for (; i < length && term[i] != '\0'; i++) {
        if (tolower((unsigned char)start[i]) != tolower((unsigned char)term[i])) {
            return 0;
        }
    }
    return i == length && term[i] == '\0';
}

static int document_relevant(const Document *doc, char terms[][MAX_TERM_LEN], int nterms) {
    const char *path;

    if (doc == NULL) {
        return 0;
    }
    path = doc->filepath;
    while (*path != '\0') {
        const char *start = path;
        int length = 0;
        while (*path != '\0' && *path != '/' && *path != '\\') {
            path++;
            length++;
        }
        for (int t = 0; t < nterms; t++) {
            if (terms[t][0] != '\0' && component_equals(start, length, terms[t])) {
                return 1;
            }
        }
        if (*path != '\0') {
            path++;
        }
    }
    return 0;
}

void write_quality(FILE *fp, const Collection *col, const SearchResult *rs,
                   char terms[][MAX_TERM_LEN], int nterms, int k) {
    int total_relevant = 0;
    int relevant_at_k = 0;
    int first_rank = 0;
    int limit;

    if (fp == NULL || col == NULL || rs == NULL || k <= 0) {
        return;
    }
    for (int i = 0; i < col->doc_count; i++) {
        if (document_relevant(&col->docs[i], terms, nterms)) {
            total_relevant++;
        }
    }
    if (total_relevant == 0) {
        fprintf(fp, "quality: not applicable, no folder name matches the query\n");
        return;
    }

    limit = rs->count < k ? rs->count : k;
    for (int i = 0; i < rs->count; i++) {
        const Document *doc = find_document(col, rs->items[i].doc_id);
        if (!document_relevant(doc, terms, nterms)) {
            continue;
        }
        if (first_rank == 0) {
            first_rank = i + 1;
        }
        if (i < limit) {
            relevant_at_k++;
        }
    }
    fprintf(fp, "Precision@%d: %.3f\n", k, (double)relevant_at_k / k);
    fprintf(fp, "Recall@%d: %.3f\n", k, (double)relevant_at_k / total_relevant);
    fprintf(fp, "MRR: %.3f\n", first_rank > 0 ? 1.0 / first_rank : 0.0);
    fprintf(fp, "relevant documents: %d\n", total_relevant);
}