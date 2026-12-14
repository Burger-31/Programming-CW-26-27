#include <stdio.h>
#include <string.h>
#include <time.h>
/* main.c */
#include "types.h"
#include "benchmark.h"
#include "report.h"

#include <stdio.h>
#include <string.h>

int collection_load(Collection *col, const char *folder);
void collection_free(Collection *col);
int tokenize_query(const char *text, char terms[][MAX_TERM_LEN], int max_terms);
int index_build(Index *idx, const Collection *col);
void index_free(Index *idx);
int index_save(const Index *idx, const char *path);
int index_load(Index *idx, const char *path);
int search_index(const Index *idx, const Collection *col,
                 char terms[][MAX_TERM_LEN], int term_count,
                 SearchResult *out);

static Collection g_col;
static Index g_idx;
static int g_loaded = 0;
static int g_indexed = 0;
static double g_build_ms = 0.0;
static SearchResult g_last;
static char g_query[256];
static int g_has_result = 0;
static int g_top_k = 10;

static int read_line(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int read_choice(int *choice) {
    char buf[64];
    char extra;
    if (!read_line("Choice: ", buf, 64)) {
        return 0;
    }
    if (sscanf(buf, "%d %c", choice, &extra) != 1) {
        printf("Enter a menu number.\n");
        return -1;
    }
    return 1;
}

static void show_stats(void) {
    int total = 0;
    if (!g_loaded) {
        printf("Load a collection first.\n");
        return;
    }
    for (int i = 0; i < g_col.doc_count; i++) {
        total += g_col.docs[i].term_count;
    }
    printf("documents: %d\n", g_col.doc_count);
    printf("total terms: %d\n", total);
    if (g_indexed) {
        printf("unique terms: %d\n", g_idx.term_count);
        printf("postings: %d\n", g_idx.posting_count);
        printf("index build: %.3f ms\n", g_build_ms);
    } else {
        printf("unique terms: build the index first\n");
    }
    int shown = g_col.doc_count < 20 ? g_col.doc_count : 20;
    for (int i = 0; i < shown; i++) {
        printf("%4d  %-24s  terms %d\n", g_col.docs[i].id,
               g_col.docs[i].filename, g_col.docs[i].term_count);
    }
    if (g_col.doc_count > shown) {
        printf("... %d more documents are not shown here.\n",
               g_col.doc_count - shown);
    }
}

static void do_search(void) {
    char text[256];
    char terms[MAX_QUERY_TERMS][MAX_TERM_LEN];
    int top_k = 10;
    char extra;
    char buf[64];

    if (!g_loaded || !g_indexed) {
        printf("Load the collection and build the index first.\n");
        return;
    }
    if (!read_line("Query: ", text, 256)) {
        return;
    }
    int n = tokenize_query(text, terms, MAX_QUERY_TERMS);
    if (n <= 0) {
        printf("Empty query.\n");
        return;
    }
    n = dedupe_terms(terms, n);
    if (!read_line("Top K [10]: ", buf, 64) || buf[0] == '\0') {
        top_k = 10;
    } else if (sscanf(buf, "%d %c", &top_k, &extra) != 1 || top_k <= 0) {
        printf("Top K must be a positive integer.\n");
        return;
    }

    result_free(&g_last);
    if (!search_index(&g_idx, &g_col, terms, n, &g_last)) {
        printf("Search failed.\n");
        g_has_result = 0;
        return;
    }
    strcpy(g_query, text);
    g_has_result = 1;
    g_top_k = top_k;
    print_results(&g_col, &g_last, top_k);
    write_quality(stdout, &g_col, &g_last, terms, n, top_k);
}

int main(void) {
    int choice = -1;
    printf("Document Search\n");
    while (choice != 0) {
        printf("\n1 Load Collection\n2 Build Index\n3 Show Statistics\n");
        printf("4 Search\n5 View Document\n6 Save Report\n");
        printf("7 Benchmark\n8 Save Index\n9 Load Index\n0 Exit\n");
        int rc = read_choice(&choice);
        if (rc == 0) {
            break;
        }
        if (rc < 0) {
            continue;
        }

        if (choice == 1) {
            char folder[MAX_NAME_LEN];
            if (!read_line("Folder: ", folder, MAX_NAME_LEN)) {
                break;
            }
            collection_free(&g_col);
            index_free(&g_idx);
            g_loaded = 0;
            g_indexed = 0;
            g_build_ms = 0.0;
            g_top_k = 10;
            result_free(&g_last);
            g_has_result = 0;
            if (collection_load(&g_col, folder)) {
                g_loaded = 1;
                printf("Loaded %d documents.\n", g_col.doc_count);
            } else {
                printf("Could not load that folder.\n");
            }
        } else if (choice == 2) {
            if (!g_loaded) {
                printf("Load a collection first.\n");
            } else {
                index_free(&g_idx);
                printf("Building index, please wait...\n");
                fflush(stdout);
                clock_t t0 = clock();
                g_indexed = index_build(&g_idx, &g_col);
                if (g_indexed) {
                    g_build_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
                    printf("Index built in %.3f ms. Terms %d, postings %d.\n",
                           g_build_ms, g_idx.term_count, g_idx.posting_count);
                } else {
                    g_build_ms = 0.0;
                    printf("Index build failed.\n");
                }
            }
        } else if (choice == 3) {
            show_stats();
        } else if (choice == 4) {
            do_search();
        } else if (choice == 5) {
            char buf[64];
            int id;
            char extra;
            if (!g_loaded) {
                printf("Load a collection first.\n");
            } else if (!read_line("Document ID: ", buf, 64) ||
                       sscanf(buf, "%d %c", &id, &extra) != 1) {
                printf("Enter a document ID.\n");
            } else {
                const Document *doc = find_document(&g_col, id);
                if (doc == NULL) {
                    printf("No document with that ID.\n");
                } else {
                    FILE *file = fopen(doc->filepath, "r");
                    char line[1024];
                    printf("%d %s\n", doc->id, doc->filepath);
                    if (file == NULL) {
                        printf("Cannot open that file.\n");
                    } else {
                        while (fgets(line, (int)sizeof(line), file) != NULL) {
                            fputs(line, stdout);
                        }
                        fclose(file);
                        printf("\n");
                    }
                }
            }
        } else if (choice == 6) {
            if (!g_loaded) {
                printf("Load a collection first.\n");
            } else {
                save_report("report.txt", &g_col, &g_idx, g_indexed, g_build_ms,
                            g_has_result ? g_query : NULL,
                            g_has_result ? &g_last : NULL, g_top_k);
            }
        } else if (choice == 7) {
            char buf[64];
            int repeats = 20;
            if (!g_loaded) {
                printf("Load a collection first.\n");
            } else {
                if (read_line("Repeats [20]: ", buf, 64) && buf[0] != '\0') {
                    if (sscanf(buf, "%d", &repeats) != 1) {
                        printf("Enter a whole number of repeats.\n");
                        continue;
                    }
                }
                run_benchmark(&g_col, &g_idx, g_indexed, g_build_ms,
                              "queries.txt", repeats, 10);
            }
        } else if (choice == 8) {
            if (!g_indexed) {
                printf("Build the index first.\n");
            } else if (!index_save(&g_idx, "index.dat")) {
                printf("Could not save index.dat\n");
            } else {
                printf("Saved index.dat\n");
            }
        } else if (choice == 9) {
            char path[MAX_NAME_LEN];
            if (!g_loaded) {
                printf("Load a collection first.\n");
            } else if (!read_line("Index file [index.dat]: ", path, MAX_NAME_LEN)) {
                break;
            } else {
                if (path[0] == '\0') {
                    strcpy(path, "index.dat");
                }
                index_free(&g_idx);
                g_indexed = 0;
                g_build_ms = 0.0;
                if (!index_load(&g_idx, path)) {
                    printf("Could not load %s\n", path);
                } else {
                    g_indexed = 1;
                    printf("Loaded %s\n", path);
                }
            }
        } else if (choice != 0) {
            printf("No such menu item.\n");
        }
    }

    result_free(&g_last);
    index_free(&g_idx);
    collection_free(&g_col);
    return 0;
}