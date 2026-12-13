#ifndef INDEX_H
#define INDEX_H

#include "types.h"

/* 倒排记录节点（内层链表）：记录某个词在某篇文档中的出现次数 */
struct Record {
    int doc_id;
    int freq;
    struct Record *next;
};

/* 词项节点（外层链表）：记录唯一词及其对应的倒排记录链表 */
struct TermNode {
    char *word;
    struct Record *records;
    struct TermNode *next;
};

/* 核心索引构建与按词查询 */
struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id);
struct Record* search_word(struct TermNode *head, const char *word);

/* 索引统计（供统计报告模块与相关性打分模块调用） */
int count_unique_terms(struct TermNode *head);
int count_total_postings(struct TermNode *head);
int get_doc_freq(struct TermNode *head, const char *word);
void print_index_stats(struct TermNode *head);

/* 索引持久化：保存索引到文件 & 从文件重新加载索引 */
int save_index(struct TermNode *head, const char *filename);
struct TermNode* load_index(const char *filename);

/* 打印与动态内存释放 */
void print_index(struct TermNode *head);
void free_index(struct TermNode *head);

/* 与全组公共 types.h / main.c / search.c 对接的标准接口 */
int index_insert(Index *idx, const char *term, int doc_id);
const Posting* index_search(const Index *idx, const char *term);
int index_build(Index *idx, const Collection *col);
void index_free(Index *idx);
int index_save(const Index *idx, const char *path);
int index_load(Index *idx, const char *path);

#endif
