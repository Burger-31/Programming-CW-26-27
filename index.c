#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

/* 内部辅助函数：创建一个新的倒排记录节点 */
static struct Record* create_record(int doc_id, int freq) {
    if (doc_id < 0 || freq <= 0) {
        return NULL;
    }

    struct Record *new_rec = malloc(sizeof(struct Record));
    if (new_rec == NULL) {
        return NULL;
    }

    new_rec->doc_id = doc_id;
    new_rec->freq = freq;
    new_rec->next = NULL;
    return new_rec;
}

/* 向倒排索引中插入一个词（若已存在则累加词频或新增文档节点） */
struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id) {
    /* 边界与空指针保护：忽略空指针、空字符串或非法文档 ID */
    if (word == NULL || word[0] == '\0' || doc_id < 0) {
        return head;
    }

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

            struct Record *new_rec = create_record(doc_id, 1);
            if (new_rec == NULL) {
                return head;
            }
            new_rec->next = curr->records;
            curr->records = new_rec;
            return head;
        }
        curr = curr->next;
    }

    /* 词项首次出现，动态分配新的 TermNode 节点 */
    struct TermNode *new_term = malloc(sizeof(struct TermNode));
    if (new_term == NULL) {
        return head;
    }

    new_term->word = malloc(strlen(word) + 1);
    if (new_term->word == NULL) {
        free(new_term);
        return head;
    }
    strcpy(new_term->word, word);

    new_term->records = create_record(doc_id, 1);
    if (new_term->records == NULL) {
        free(new_term->word);
        free(new_term);
        return head;
    }

    new_term->next = head;
    return new_term;
}

/* 按词查找对应的倒排记录链表（未找到或输入非法时返回 NULL） */
struct Record* search_word(struct TermNode *head, const char *word) {
    if (head == NULL || word == NULL || word[0] == '\0') {
        return NULL;
    }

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

/*
 * 将倒排索引保存到文本文件（成功返回 1，失败返回 0）
 * 文件格式说明（可用于报告 4.9 节）：
 *   第 1 行：INDEX_V1 <唯一词总数>
 *   后续每行：<单词长度> <单词> <文档记录数> <doc_id_1> <freq_1> <doc_id_2> <freq_2> ...
 */
int save_index(struct TermNode *head, const char *filename) {
    if (head == NULL || filename == NULL || filename[0] == '\0') {
        return 0;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    int term_count = count_unique_terms(head);
    if (fprintf(fp, "INDEX_V1 %d\n", term_count) < 0) {
        fclose(fp);
        return 0;
    }

    struct TermNode *curr = head;
    while (curr != NULL) {
        int word_len = (int)strlen(curr->word);
        int rec_count = 0;
        struct Record *rec = curr->records;

        while (rec != NULL) {
            rec_count++;
            rec = rec->next;
        }

        if (fprintf(fp, "%d %s %d", word_len, curr->word, rec_count) < 0) {
            fclose(fp);
            return 0;
        }

        rec = curr->records;
        while (rec != NULL) {
            if (fprintf(fp, " %d %d", rec->doc_id, rec->freq) < 0) {
                fclose(fp);
                return 0;
            }
            rec = rec->next;
        }

        if (fprintf(fp, "\n") < 0) {
            fclose(fp);
            return 0;
        }

        curr = curr->next;
    }

    if (fclose(fp) != 0) {
        return 0;
    }

    return 1;
}

/* 从索引文件直接重新加载倒排索引（无需重读原文档；失败返回 NULL） */
struct TermNode* load_index(const char *filename) {
    if (filename == NULL || filename[0] == '\0') {
        return NULL;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return NULL;
    }

    char magic[16];
    int term_count = 0;
    if (fscanf(fp, "%15s %d", magic, &term_count) != 2 ||
        strcmp(magic, "INDEX_V1") != 0 ||
        term_count <= 0) {
        fclose(fp);
        return NULL;
    }

    struct TermNode *head = NULL;
    struct TermNode *term_tail = NULL;

    for (int i = 0; i < term_count; i++) {
        int word_len = 0;
        if (fscanf(fp, "%d", &word_len) != 1 || word_len <= 0 || word_len > 65535) {
            free_index(head);
            fclose(fp);
            return NULL;
        }

        /* 读取单词长度与单词之间的单个空格分隔符 */
        int sep = fgetc(fp);
        if (sep != ' ') {
            free_index(head);
            fclose(fp);
            return NULL;
        }

        struct TermNode *new_term = malloc(sizeof(struct TermNode));
        if (new_term == NULL) {
            free_index(head);
            fclose(fp);
            return NULL;
        }

        new_term->word = malloc((size_t)word_len + 1);
        if (new_term->word == NULL) {
            free(new_term);
            free_index(head);
            fclose(fp);
            return NULL;
        }

        if (fread(new_term->word, 1, (size_t)word_len, fp) != (size_t)word_len) {
            free(new_term->word);
            free(new_term);
            free_index(head);
            fclose(fp);
            return NULL;
        }
        new_term->word[word_len] = '\0';
        new_term->records = NULL;
        new_term->next = NULL;

        /* 用尾指针按原顺序挂入外层链表，方便出错时统一由 free_index 清理 */
        if (head == NULL) {
            head = new_term;
            term_tail = new_term;
        } else {
            term_tail->next = new_term;
            term_tail = new_term;
        }

        int rec_count = 0;
        if (fscanf(fp, "%d", &rec_count) != 1 || rec_count <= 0) {
            free_index(head);
            fclose(fp);
            return NULL;
        }

        struct Record *rec_tail = NULL;
        for (int j = 0; j < rec_count; j++) {
            int doc_id = -1;
            int freq = 0;
            if (fscanf(fp, "%d %d", &doc_id, &freq) != 2 || doc_id < 0 || freq <= 0) {
                free_index(head);
                fclose(fp);
                return NULL;
            }

            struct Record *new_rec = create_record(doc_id, freq);
            if (new_rec == NULL) {
                free_index(head);
                fclose(fp);
                return NULL;
            }

            if (new_term->records == NULL) {
                new_term->records = new_rec;
                rec_tail = new_rec;
            } else {
                rec_tail->next = new_rec;
                rec_tail = new_rec;
            }
        }
    }

    fclose(fp);
    return head;
}

/* 打印整个倒排索引 */
void print_index(struct TermNode *head) {
    if (head == NULL) {
        printf("(empty index)\n");
        return;
    }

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

/* 释放整个倒排索引占用的动态内存（先释放内层 Record，再释放 word 和 TermNode） */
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

/* =========================================================================
 * 与全组公共 types.h / main.c / search.c 对接的标准化接口实现
 * ========================================================================= */

static Posting* create_posting(int doc_id, int frequency) {
    if (doc_id < 0 || frequency <= 0) {
        return NULL;
    }

    Posting *p = malloc(sizeof(Posting));
    if (p == NULL) {
        return NULL;
    }

    p->doc_id = doc_id;
    p->frequency = frequency;
    p->next = NULL;
    return p;
}

/* 释放 Index 结构体中的所有 TermEntry 与 Posting 节点，并重置计数 */
void index_free(Index *idx) {
    if (idx == NULL) {
        return;
    }

    TermEntry *curr = idx->head;
    while (curr != NULL) {
        TermEntry *next_entry = curr->next;
        Posting *p = curr->postings;
        while (p != NULL) {
            Posting *next_p = p->next;
            free(p);
            p = next_p;
        }
        free(curr);
        curr = next_entry;
    }

    idx->head = NULL;
    idx->term_count = 0;
    idx->posting_count = 0;
}

/* 向公共 Index 中插入一个词项（成功返回 1，失败返回 0） */
int index_insert(Index *idx, const char *term, int doc_id) {
    if (idx == NULL || term == NULL || term[0] == '\0' || doc_id < 0) {
        return 0;
    }

    char word_buf[MAX_TERM_LEN];
    strncpy(word_buf, term, MAX_TERM_LEN - 1);
    word_buf[MAX_TERM_LEN - 1] = '\0';

    TermEntry *curr = idx->head;
    while (curr != NULL) {
        if (strcmp(curr->term, word_buf) == 0) {
            Posting *p = curr->postings;
            while (p != NULL) {
                if (p->doc_id == doc_id) {
                    p->frequency++;
                    return 1;
                }
                p = p->next;
            }

            Posting *new_p = create_posting(doc_id, 1);
            if (new_p == NULL) {
                return 0;
            }
            new_p->next = curr->postings;
            curr->postings = new_p;
            idx->posting_count++;
            return 1;
        }
        curr = curr->next;
    }

    TermEntry *new_entry = malloc(sizeof(TermEntry));
    if (new_entry == NULL) {
        return 0;
    }

    Posting *new_p = create_posting(doc_id, 1);
    if (new_p == NULL) {
        free(new_entry);
        return 0;
    }

    strcpy(new_entry->term, word_buf);
    new_entry->postings = new_p;
    new_entry->next = idx->head;
    idx->head = new_entry;
    idx->term_count++;
    idx->posting_count++;
    return 1;
}

/* 在公共 Index 中按词查找对应的 Posting 链表（供 search.c 调用） */
const Posting* index_search(const Index *idx, const char *term) {
    if (idx == NULL || idx->head == NULL || term == NULL || term[0] == '\0') {
        return NULL;
    }

    char word_buf[MAX_TERM_LEN];
    strncpy(word_buf, term, MAX_TERM_LEN - 1);
    word_buf[MAX_TERM_LEN - 1] = '\0';

    const TermEntry *curr = idx->head;
    while (curr != NULL) {
        if (strcmp(curr->term, word_buf) == 0) {
            return curr->postings;
        }
        curr = curr->next;
    }

    return NULL;
}

/* 从 Collection 批量构建整个倒排索引（供 main.c 调用） */
int index_build(Index *idx, const Collection *col) {
    if (idx == NULL || col == NULL || col->doc_count < 0) {
        return 0;
    }
    if (col->doc_count > 0 && col->docs == NULL) {
        return 0;
    }

    index_free(idx);

    for (int d = 0; d < col->doc_count; d++) {
        const Document *doc = &col->docs[d];
        if (doc->terms == NULL || doc->term_count <= 0) {
            continue;
        }

        for (int i = 0; i < doc->term_count; i++) {
            if (doc->terms[i] == NULL || doc->terms[i][0] == '\0') {
                continue;
            }
            if (!index_insert(idx, doc->terms[i], doc->id)) {
                index_free(idx);
                return 0;
            }
        }
    }

    return 1;
}

/* 将公共 Index 保存到文件（供 main.c 菜单 8 Save Index 调用） */
int index_save(const Index *idx, const char *path) {
    if (idx == NULL || path == NULL || path[0] == '\0' || idx->term_count < 0) {
        return 0;
    }

    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }

    if (fprintf(fp, "INDEX_V1 %d\n", idx->term_count) < 0) {
        fclose(fp);
        return 0;
    }

    const TermEntry *curr = idx->head;
    while (curr != NULL) {
        int word_len = (int)strlen(curr->term);
        int rec_count = 0;
        const Posting *p = curr->postings;

        while (p != NULL) {
            rec_count++;
            p = p->next;
        }

        if (fprintf(fp, "%d %s %d", word_len, curr->term, rec_count) < 0) {
            fclose(fp);
            return 0;
        }

        p = curr->postings;
        while (p != NULL) {
            if (fprintf(fp, " %d %d", p->doc_id, p->frequency) < 0) {
                fclose(fp);
                return 0;
            }
            p = p->next;
        }

        if (fprintf(fp, "\n") < 0) {
            fclose(fp);
            return 0;
        }

        curr = curr->next;
    }

    if (fclose(fp) != 0) {
        return 0;
    }

    return 1;
}

/* 从索引文件加载公共 Index（供 main.c 调用；成功返回 1，失败返回 0） */
int index_load(Index *idx, const char *path) {
    if (idx == NULL || path == NULL || path[0] == '\0') {
        return 0;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }

    char magic[16];
    int term_count = -1;
    if (fscanf(fp, "%15s %d", magic, &term_count) != 2 ||
        strcmp(magic, "INDEX_V1") != 0 ||
        term_count < 0) {
        fclose(fp);
        return 0;
    }

    Index temp = {NULL, 0, 0};
    TermEntry *term_tail = NULL;

    for (int i = 0; i < term_count; i++) {
        int word_len = 0;
        if (fscanf(fp, "%d", &word_len) != 1 ||
            word_len <= 0 ||
            word_len >= MAX_TERM_LEN) {
            index_free(&temp);
            fclose(fp);
            return 0;
        }

        int sep = fgetc(fp);
        if (sep != ' ') {
            index_free(&temp);
            fclose(fp);
            return 0;
        }

        TermEntry *new_entry = malloc(sizeof(TermEntry));
        if (new_entry == NULL) {
            index_free(&temp);
            fclose(fp);
            return 0;
        }

        if (fread(new_entry->term, 1, (size_t)word_len, fp) != (size_t)word_len) {
            free(new_entry);
            index_free(&temp);
            fclose(fp);
            return 0;
        }
        new_entry->term[word_len] = '\0';
        new_entry->postings = NULL;
        new_entry->next = NULL;

        if (temp.head == NULL) {
            temp.head = new_entry;
            term_tail = new_entry;
        } else {
            term_tail->next = new_entry;
            term_tail = new_entry;
        }
        temp.term_count++;

        int rec_count = 0;
        if (fscanf(fp, "%d", &rec_count) != 1 || rec_count <= 0) {
            index_free(&temp);
            fclose(fp);
            return 0;
        }

        Posting *post_tail = NULL;
        for (int j = 0; j < rec_count; j++) {
            int doc_id = -1;
            int freq = 0;
            if (fscanf(fp, "%d %d", &doc_id, &freq) != 2 || doc_id < 0 || freq <= 0) {
                index_free(&temp);
                fclose(fp);
                return 0;
            }

            Posting *new_p = create_posting(doc_id, freq);
            if (new_p == NULL) {
                index_free(&temp);
                fclose(fp);
                return 0;
            }

            if (new_entry->postings == NULL) {
                new_entry->postings = new_p;
                post_tail = new_p;
            } else {
                post_tail->next = new_p;
                post_tail = new_p;
            }
            temp.posting_count++;
        }
    }

    fclose(fp);
    index_free(idx);
    *idx = temp;
    return 1;
}
