#include <stdio.h>
#include <string.h>
#include "index.h"

int main(void) {
    struct TermNode *index = NULL;
    const char *save_path = "test_saved_index.txt";
    const char *broken_path = "test_broken_index.txt";

    printf("--- Test 1: Basic insert and search ---\n");
    // Test with words from 3 documents
    index = insert_word(index, "renewable", 1);
    index = insert_word(index, "energy", 1);
    index = insert_word(index, "renewable", 1);

    index = insert_word(index, "energy", 2);
    index = insert_word(index, "solar", 2);

    index = insert_word(index, "renewable", 3);

    print_index(index);

    printf("\nSearch 'energy':\n");
    struct Record *res = search_word(index, "energy");
    if (res != NULL) {
        while (res != NULL) {
            printf("  doc %d, freq %d\n", res->doc_id, res->freq);
            res = res->next;
        }
    } else {
        printf("  not found\n");
        return 1;
    }

    printf("\nSearch 'water' (not in index):\n");
    if (search_word(index, "water") == NULL) {
        printf("  not found (expected)\n");
    } else {
        printf("  unexpected match!\n");
        return 1;
    }

    printf("\n--- Test 2: Index statistics ---\n");
    print_index_stats(index);
    printf("Document frequency of 'renewable': %d\n", get_doc_freq(index, "renewable"));
    if (count_unique_terms(index) != 3 || count_total_postings(index) != 5) {
        printf("Statistics check failed!\n");
        return 1;
    }

    printf("\n--- Test 3: Edge cases and invalid inputs ---\n");
    index = insert_word(index, NULL, 1);
    index = insert_word(index, "", 1);
    index = insert_word(index, "wind", -1);
    if (search_word(index, NULL) != NULL || search_word(index, "") != NULL) {
        printf("Invalid search check failed!\n");
        return 1;
    }
    if (load_index("missing_file.txt") != NULL) {
        printf("Missing file check failed!\n");
        return 1;
    }
    printf("Edge cases passed.\n");

    printf("\n--- Test 4: Save and reload index ---\n");
    if (!save_index(index, save_path)) {
        printf("Failed to save index!\n");
        return 1;
    }
    free_index(index);
    index = NULL;

    struct TermNode *reloaded = load_index(save_path);
    if (reloaded == NULL) {
        printf("Failed to reload index!\n");
        return 1;
    }
    print_index(reloaded);

    if (count_unique_terms(reloaded) != 3 || count_total_postings(reloaded) != 5) {
        printf("Reloaded index data mismatch!\n");
        return 1;
    }

    // Test broken file handling
    FILE *bad_fp = fopen(broken_path, "w");
    if (bad_fp != NULL) {
        fprintf(bad_fp, "INDEX 2\nhello 1 1 3\nBROKEN\n");
        fclose(bad_fp);
        if (load_index(broken_path) != NULL) {
            printf("Broken file should return NULL!\n");
            return 1;
        }
        remove(broken_path);
    }

    remove(save_path);
    free_index(reloaded);
    printf("Save and reload passed.\n");

    printf("\n--- Test 5: Shared types.h interface ---\n");
    char *doc1_terms[] = {"renewable", "energy", "renewable"};
    char *doc2_terms[] = {"energy", "solar"};
    Document docs[2];
    docs[0].id = 1;
    strcpy(docs[0].filename, "doc01.txt");
    docs[0].terms = doc1_terms;
    docs[0].term_count = 3;

    docs[1].id = 2;
    strcpy(docs[1].filename, "doc02.txt");
    docs[1].terms = doc2_terms;
    docs[1].term_count = 2;

    Collection col;
    col.docs = docs;
    col.doc_count = 2;

    Index shared_idx;
    shared_idx.head = NULL;
    shared_idx.term_count = 0;
    shared_idx.posting_count = 0;

    if (!index_build(&shared_idx, &col)) {
        printf("index_build failed!\n");
        return 1;
    }
    printf("Built shared index: %d terms, %d postings\n",
           shared_idx.term_count, shared_idx.posting_count);

    if (!index_save(&shared_idx, save_path)) {
        printf("index_save failed!\n");
        return 1;
    }
    index_free(&shared_idx);

    if (!index_load(&shared_idx, save_path)) {
        printf("index_load failed!\n");
        return 1;
    }
    remove(save_path);
    index_free(&shared_idx);
    printf("Shared interface passed.\n");

    printf("\nAll tests passed and memory freed.\n");
    return 0;
}
