#include <stdio.h>
#include "index.h"

int main() {
    struct TermNode *index = NULL;

    // test with words from 3 documents
    index = insert_word(index, "renewable", 1);
    index = insert_word(index, "energy", 1);
    index = insert_word(index, "renewable", 1);

    index = insert_word(index, "energy", 2);
    index = insert_word(index, "solar", 2);

    index = insert_word(index, "renewable", 3);

    print_index(index);

    printf("\nsearch energy:\n");
    struct Record *res = search_word(index, "energy");

    if (res != NULL) {
        while (res != NULL) {
            printf("doc %d, freq %d\n", res->doc_id, res->freq);
            res = res->next;
        }
    } else {
        printf("not found\n");
    }

    printf("\nsearch water:\n");
    if (search_word(index, "water") == NULL) {
        printf("not found\n");
    }

    free_index(index);
    printf("\nfree done\n");

    return 0;
}
