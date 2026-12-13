#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

struct Record* create_record(int doc_id) {
    struct Record *new_rec = malloc(sizeof(struct Record));
    new_rec->doc_id = doc_id;
    new_rec->freq = 1;
    new_rec->next = NULL;
    return new_rec;
}

struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id) {
    struct TermNode *curr = head;

    while (curr != NULL) {
        if (strcmp(curr->word, word) == 0) {
            struct Record *rec = curr->records;

            while (rec != NULL) {
                if (rec->doc_id == doc_id) {
                    rec->freq++;
                    return head;
                }
                rec = rec->next;
            }

            struct Record *new_rec = create_record(doc_id);
            new_rec->next = curr->records;
            curr->records = new_rec;
            return head;
        }
        curr = curr->next;
    }

    struct TermNode *new_term = malloc(sizeof(struct TermNode));
    new_term->word = malloc(strlen(word) + 1);
    strcpy(new_term->word, word);
    new_term->records = create_record(doc_id);
    new_term->next = head;

    return new_term;
}

struct Record* search_word(struct TermNode *head, const char *word) {
    struct TermNode *curr = head;

    while (curr != NULL) {
        if (strcmp(curr->word, word) == 0) {
            return curr->records;
        }
        curr = curr->next;
    }

    return NULL;
}

void print_index(struct TermNode *head) {
    struct TermNode *curr = head;

    while (curr != NULL) {
        printf("%s -> ", curr->word);

        struct Record *rec = curr->records;
        while (rec != NULL) {
            printf("doc %d (freq: %d) ", rec->doc_id, rec->freq);
            rec = rec->next;
        }

        printf("\n");
        curr = curr->next;
    }
}

void free_index(struct TermNode *head) {
    struct TermNode *curr = head;

    while (curr != NULL) {
        struct TermNode *next_term = curr->next;

        struct Record *rec = curr->records;
        while (rec != NULL) {
            struct Record *next_rec = rec->next;
            free(rec);
            rec = next_rec;
        }

        free(curr->word);
        free(curr);
        curr = next_term;
    }
}
