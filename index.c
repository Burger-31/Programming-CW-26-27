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

/* 统计索引中唯一词的总数（外层 TermNode 链表长度） */
int count_unique_terms(struct TermNode *head) {
    int count = 0;
    struct TermNode *curr = head;

    while (curr != NULL) {
        count++;
        curr = curr->next;
    }

    return count;
}

/* 统计所有词项下的倒排记录节点总数（内层 Record 节点总和） */
int count_total_postings(struct TermNode *head) {
    int total = 0;
    struct TermNode *curr = head;

    while (curr != NULL) {
        struct Record *rec = curr->records;
        while (rec != NULL) {
            total++;
            rec = rec->next;
        }
        curr = curr->next;
    }

    return total;
}

/* 获取某个词的文档频率（即包含该词的不同文档篇数） */
int get_doc_freq(struct TermNode *head, const char *word) {
    struct Record *rec = search_word(head, word);
    int df = 0;

    while (rec != NULL) {
        df++;
        rec = rec->next;
    }

    return df;
}

/* 打印索引整体统计信息 */
void print_index_stats(struct TermNode *head) {
    int unique_terms = count_unique_terms(head);
    int total_postings = count_total_postings(head);
    double avg_postings = (unique_terms > 0)
                          ? (double)total_postings / unique_terms
                          : 0.0;

    printf("=== Inverted Index Statistics ===\n");
    printf("Unique indexed terms : %d\n", unique_terms);
    printf("Total posting entries: %d\n", total_postings);
    printf("Avg postings / term  : %.2f\n", avg_postings);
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
