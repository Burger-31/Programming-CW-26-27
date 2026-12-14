/* benchmark.c */
#include "benchmark.h"
#include "report.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int search_index(const Index *idx, const Collection *col,
                 char terms[][MAX_TERM_LEN], int term_count,
                 SearchResult *out);
void result_free(SearchResult *rs);
int tokenize_query(const char *text, char terms[][MAX_TERM_LEN], int max_terms);

static int cmp_score(const void *pa, const void *pb) {
    const Score *a = pa;
    const Score *b = pb;
    if (a->score != b->score) {
        return (a->score < b->score) - (a->score > b->score);
    }
    return (a->doc_id > b->doc_id) - (a->doc_id < b->doc_id);
}

int dedupe_terms(char terms[][MAX_TERM_LEN], int n) {
    int w = 0;
    for (int i = 0; i < n; i++) {
        int seen = 0;
        for (int j = 0; j < w; j++) {
            if (strcmp(terms[j], terms[i]) == 0) {
                seen = 1;
            }
        }
        if (!seen) {
            if (w != i) {
                strcpy(terms[w], terms[i]);
            }
            w++;
        }
    }
    return w;
}

static void add_matched(char *dest, const char *term) {
    size_t used = strlen(dest);
    size_t need = strlen(term) + (used > 0 ? 2 : 0);
    if (used + need + 1 >= MAX_MATCHED_LEN) {
        return;
    }
    if (used > 0) {
        strcat(dest, ", ");
    }
    strcat(dest, term);
}

int linear_scan(const Collection *col, char terms[][MAX_TERM_LEN],
                int term_count, SearchResult *out) {
    out->items = NULL;
    out->count = 0;
    if (col == NULL || col->doc_count <= 0 || term_count <= 0) {
        return 1;
    }

    Score *items = malloc((size_t)col->doc_count * sizeof(Score));
    if (items == NULL) {
        return 0;
    }

    int n = 0;
    for (int d = 0; d < col->doc_count; d++) {
        const Document *doc = &col->docs[d];
        int score = 0;
        int matched = 0;
        char shown[MAX_MATCHED_LEN] = "";

        if (doc->terms == NULL) {
            continue;
        }
        for (int t = 0; t < term_count; t++) {
            int freq = 0;
            for (int i = 0; i < doc->term_count; i++) {
                if (doc->terms[i] != NULL &&
                    strcmp(doc->terms[i], terms[t]) == 0) {
                    freq++;
                }
            }
            if (freq > 0) {
                score += freq;
                matched++;
                add_matched(shown, terms[t]);
            }
        }
        if (score > 0) {
            items[n].doc_id = doc->id;
            items[n].score = score;
            items[n].matched_terms = matched;
            strcpy(items[n].matched, shown);
            n++;
        }
    }

    qsort(items, (size_t)n, sizeof(Score), cmp_score);
    out->items = items;
    out->count = n;
    return 1;
}

static double elapsed_ms(clock_t start) {
    return (double)(clock() - start) * 1000.0 / CLOCKS_PER_SEC;
}

static int same_results(const SearchResult *a, const SearchResult *b) {
    if (a->count != b->count) {
        return 0;
    }
    for (int i = 0; i < a->count; i++) {
        if (a->items[i].doc_id != b->items[i].doc_id ||
            a->items[i].score != b->items[i].score) {
            return 0;
        }
    }
    return 1;
}

static const char *builtin_queries[] = {
    "football",
    "tennis",
    "rugby",
    "cricket",
    "athletics",
    "football tennis",
    "quantumbanana"
};

static int load_query_lines(const char *path, char lines[][256], int max_lines) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return -1;
    }
    int n = 0;
    while (n < max_lines && fgets(lines[n], 256, fp) != NULL) {
        lines[n][strcspn(lines[n], "\r\n")] = '\0';
        if (lines[n][0] != '\0') {
            n++;
        }
    }
    fclose(fp);
    return n;
}

/* Run each query with a linear scan and with the inverted index.
   Compare the document IDs and scores, and record the query time.
   Index construction time is not included in the query time. */
int run_benchmark(const Collection *col, const Index *idx, int has_index,
                  double build_ms, const char *query_file,
                  int repeats, int top_k) {
    char lines[100][256];
    int query_count = 0;

    if (col == NULL || col->doc_count <= 0) {
        printf("Load a collection before benchmarking.\n");
        return 0;
    }
    if (repeats < 1) {
        repeats = 20;
    }
    if (repeats > 5000) {
        repeats = 5000;
    }

    if (query_file != NULL) {
        query_count = load_query_lines(query_file, lines, 100);
    }
    if (query_count <= 0) {
        query_count = (int)(sizeof builtin_queries / sizeof builtin_queries[0]);
        for (int i = 0; i < query_count; i++) {
            strcpy(lines[i], builtin_queries[i]);
        }
        printf("Using the built-in sample queries.\n");
    }

    FILE *out = fopen("benchmark.txt", "w");
    if (out == NULL) {
        printf("Cannot write benchmark.txt\n");
        return 0;
    }

    fprintf(out, "documents: %d\nbuild_ms: %.3f\nrepeats: %d\n\n",
            col->doc_count, build_ms, repeats);
    fprintf(out, "%-24s %14s %14s %s\n",
            "query", "linear_avg_ms", "index_avg_ms", "results");
    printf("%-24s %14s %14s %s\n",
           "query", "linear_avg_ms", "index_avg_ms", "results");

    double worst_linear = 0.0;
    double worst_index = 0.0;
    double sum_linear = 0.0;
    double sum_index = 0.0;

    for (int q = 0; q < query_count; q++) {
        char terms[MAX_QUERY_TERMS][MAX_TERM_LEN];
        int nterms = tokenize_query(lines[q], terms, MAX_QUERY_TERMS);
        if (nterms < 0) {
            nterms = 0;
        }
        nterms = dedupe_terms(terms, nterms);

        SearchResult linear_rs = {0};
        SearchResult index_rs = {0};
        int index_ok = 0;
        linear_scan(col, terms, nterms, &linear_rs);
        if (has_index) {
            index_ok = search_index(idx, col, terms, nterms, &index_rs);
        }

        const char *verdict;
        if (!has_index || !index_ok) {
            verdict = "index-not-run";
        } else if (same_results(&linear_rs, &index_rs)) {
            verdict = "same";
        } else {
            verdict = "DIFFER";
        }
        SearchResult held = index_rs;
        index_rs.items = NULL;
        index_rs.count = 0;
        result_free(&linear_rs);

        clock_t t0 = clock();
        for (int r = 0; r < repeats; r++) {
            linear_scan(col, terms, nterms, &linear_rs);
            result_free(&linear_rs);
        }
        double linear_avg = elapsed_ms(t0) / repeats;

        double index_avg = 0.0;
        if (has_index) {
            t0 = clock();
            for (int r = 0; r < repeats; r++) {
                search_index(idx, col, terms, nterms, &index_rs);
                result_free(&index_rs);
            }
            index_avg = elapsed_ms(t0) / repeats;
        }
        if (linear_avg > worst_linear) {
            worst_linear = linear_avg;
        }
        if (index_avg > worst_index) {
            worst_index = index_avg;
        }
        sum_linear += linear_avg;
        sum_index += index_avg;

        printf("%-24s %14.3f %14.3f %s\n", lines[q], linear_avg, index_avg, verdict);
        fprintf(out, "%-24s %14.3f %14.3f %s\n", lines[q], linear_avg, index_avg, verdict);
        if (has_index && index_ok) {
            int metric_k = top_k > 0 ? top_k : 10;
            write_quality(stdout, col, &held, terms, nterms, metric_k);
            write_quality(out, col, &held, terms, nterms, metric_k);
        }
        result_free(&held);
    }

    double linear_mean = sum_linear / query_count;
    double index_mean = sum_index / query_count;
    fprintf(out, "\naverage_linear_ms: %.3f\n", linear_mean);
    fprintf(out, "worst_linear_ms: %.3f\n", worst_linear);
    fprintf(out, "linear_queries_per_sec: %.3f\n",
            linear_mean > 0.0 ? 1000.0 / linear_mean : 0.0);
    if (has_index) {
        fprintf(out, "average_index_ms: %.3f\n", index_mean);
        fprintf(out, "worst_index_ms: %.3f\n", worst_index);
        fprintf(out, "index_queries_per_sec: %.3f\n",
                index_mean > 0.0 ? 1000.0 / index_mean : 0.0);
    }
    fclose(out);
    printf("Wrote benchmark.txt\n");
    printf("Build time is separate: %.3f ms. Do not add it into the query times.\n", build_ms);
    return 1;
}

#ifdef TEST_LINEAR
static void add_doc(Document *doc, int id, const char *name, char **terms, int count) {
    doc->id = id;
    strcpy(doc->filename, name);
    doc->terms = terms;
    doc->term_count = count;
}

int main(void) {
    char *d10[] = {"renewable", "renewable", "energy", "energy", "energy",
                   "energy", "energy", "energy", "energy"};
    char *d71[] = {"renewable", "renewable", "energy", "energy", "energy",
                   "energy", "energy", "energy", "energy"};
    char *d24[] = {"renewable", "renewable", "renewable", "energy", "energy",
                   "energy", "energy", "energy"};
    char *d13[] = {"energy", "energy", "energy", "energy"};
    char *d03[] = {"public", "transport"};
    Document docs[5];
    add_doc(&docs[0], 10, "doc_010.txt", d10, 9);
    add_doc(&docs[1], 71, "doc_071.txt", d71, 9);
    add_doc(&docs[2], 24, "doc_024.txt", d24, 8);
    add_doc(&docs[3], 13, "doc_013.txt", d13, 4);
    add_doc(&docs[4], 3, "doc_003.txt", d03, 2);

    Collection col = {docs, 5};
    char query[4][MAX_TERM_LEN];
    strcpy(query[0], "renewable");
    strcpy(query[1], "energy");
    strcpy(query[2], "energy");
    int n = dedupe_terms(query, 3);

    SearchResult rs;
    linear_scan(&col, query, n, &rs);
    int ids[] = {10, 71, 24, 13};
    int scores[] = {9, 9, 8, 4};
    int pass = rs.count == 4;
    for (int i = 0; pass && i < 4; i++) {
        pass = rs.items[i].doc_id == ids[i] && rs.items[i].score == scores[i];
    }
    result_free(&rs);

    char none[1][MAX_TERM_LEN];
    strcpy(none[0], "quantumbanana");
    linear_scan(&col, none, 1, &rs);
    pass = pass && rs.count == 0;
    result_free(&rs);

    printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
#endif