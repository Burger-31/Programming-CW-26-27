#include "search.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static void add_matched_term(char *dest, const char *term) {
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

static int cmp_menu_score(const void *pa, const void *pb) {
    const Score *a = pa;
    const Score *b = pb;

    if (a->score != b->score) {
        return (a->score < b->score) - (a->score > b->score);
    }
    return (a->doc_id > b->doc_id) - (a->doc_id < b->doc_id);
}

/* Look up each query term in the inverted index.
   The score is the sum of the term frequencies in the document.
   If two scores are equal, the smaller document ID comes first. */
int search_index(const Index *idx, const Collection *col,
                 char terms[][MAX_TERM_LEN], int term_count,
                 SearchResult *out) {
    int *scores;
    int *matched_counts;
    char (*shown)[MAX_MATCHED_LEN];
    int hit_count = 0;
    int t;
    int i;

    if (out == NULL) {
        return 0;
    }
    out->items = NULL;
    out->count = 0;
    if (idx == NULL || col == NULL || col->doc_count <= 0 || term_count <= 0) {
        return 1;
    }

    scores = calloc((size_t)col->doc_count, sizeof(int));
    matched_counts = calloc((size_t)col->doc_count, sizeof(int));
    shown = calloc((size_t)col->doc_count, MAX_MATCHED_LEN);
    if (scores == NULL || matched_counts == NULL || shown == NULL) {
        free(scores);
        free(matched_counts);
        free(shown);
        return 0;
    }

    for (t = 0; t < term_count; t++) {
        struct Record *posting = search_word(idx->head, terms[t]);

        while (posting != NULL) {
            int slot = -1;

            if (posting->doc_id >= 1 &&
                posting->doc_id <= col->doc_count &&
                col->docs[posting->doc_id - 1].id == posting->doc_id) {
                slot = posting->doc_id - 1;
            } else {
                for (i = 0; i < col->doc_count; i++) {
                    if (col->docs[i].id == posting->doc_id) {
                        slot = i;
                        break;
                    }
                }
            }
            if (slot >= 0 && posting->freq > 0) {
                if (matched_counts[slot] == 0 || strstr(shown[slot], terms[t]) == NULL) {
                    add_matched_term(shown[slot], terms[t]);
                    matched_counts[slot]++;
                }
                scores[slot] += posting->freq;
            }
            posting = posting->next;
        }
    }

    for (i = 0; i < col->doc_count; i++) {
        if (scores[i] > 0) {
            hit_count++;
        }
    }
    if (hit_count == 0) {
        free(scores);
        free(matched_counts);
        free(shown);
        return 1;
    }
    out->items = malloc((size_t)hit_count * sizeof(Score));
    if (out->items == NULL) {
        free(scores);
        free(matched_counts);
        free(shown);
        return 0;
    }
    out->count = 0;
    for (i = 0; i < col->doc_count; i++) {
        if (scores[i] > 0) {
            Score *item = &out->items[out->count++];
            memset(item, 0, sizeof(*item));
            item->doc_id = col->docs[i].id;
            item->score = scores[i];
            item->matched_terms = matched_counts[i];
            strncpy(item->matched, shown[i], MAX_MATCHED_LEN - 1);
        }
    }
    qsort(out->items, (size_t)out->count, sizeof(Score), cmp_menu_score);
    free(scores);
    free(matched_counts);
    free(shown);
    return 1;
}
