#ifndef INDEX_H
#define INDEX_H

#include "types.h"

// Inner linked list node: stores document ID and term frequency
struct Record {
    int doc_id;
    int freq;
    struct Record *next;
};

// Outer linked list node: stores a unique word and its posting list
struct TermNode {
    char *word;
    struct Record *records;
    struct TermNode *next;
};

// Core inverted index functions
struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id);
struct Record* search_word(struct TermNode *head, const char *word);
void print_index(struct TermNode *head);
void free_index(struct TermNode *head);

// Index statistics functions
int count_unique_terms(struct TermNode *head);
int count_total_postings(struct TermNode *head);
int get_doc_freq(struct TermNode *head, const char *word);
void print_index_stats(struct TermNode *head);

// Save index to file and reload index from file
int save_index(struct TermNode *head, const char *filename);
struct TermNode* load_index(const char *filename);

// Group integration functions matching types.h and main.c
int index_insert(Index *idx, const char *term, int doc_id);
Posting* index_search(const Index *idx, const char *term);
int index_build(Index *idx, const Collection *col);
void index_free(Index *idx);
int index_save(const Index *idx, const char *path);
int index_load(Index *idx, const char *path);

#endif
