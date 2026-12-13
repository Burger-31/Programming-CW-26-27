#ifndef INDEX_H
#define INDEX_H

struct Record {
    int doc_id;
    int freq;
    struct Record *next;
};

struct TermNode {
    char *word;
    struct Record *records;
    struct TermNode *next;
};

struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id);
struct Record* search_word(struct TermNode *head, const char *word);
void print_index(struct TermNode *head);
void free_index(struct TermNode *head);

#endif
