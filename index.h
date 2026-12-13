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

/* 索引统计（供统计报告模块与相关性打分模块调用） */
int count_unique_terms(struct TermNode *head);
int count_total_postings(struct TermNode *head);
int get_doc_freq(struct TermNode *head, const char *word);
void print_index_stats(struct TermNode *head);

void print_index(struct TermNode *head);
void free_index(struct TermNode *head);

#endif
