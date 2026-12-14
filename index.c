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

int index_build(Index *idx, const Collection *col) {
    struct TermNode *head = NULL;
    int i;
    int t;

    if (idx == NULL || col == NULL) {
        return 0;
    }
    index_free(idx);
    if (col->docs == NULL || col->doc_count <= 0) {
        return 0;
    }
    for (i = 0; i < col->doc_count; i++) {
        Document *doc = &col->docs[i];
        if (doc->terms == NULL) {
            continue;
        }
        for (t = 0; t < doc->term_count; t++) {
            if (doc->terms[t] == NULL) {
                continue;
            }
            head = insert_word(head, doc->terms[t], doc->id);
        }
    }
    idx->head = head;
    idx->term_count = count_unique_terms(head);
    idx->posting_count = count_total_postings(head);
    return 1;
}

void index_free(Index *idx) {
    if (idx == NULL) {
        return;
    }
    free_index(idx->head);
    idx->head = NULL;
    idx->term_count = 0;
    idx->posting_count = 0;
}

int index_save(const Index *idx, const char *path) {
    if (idx == NULL) {
        return 0;
    }
    return save_index(idx->head, path);
}

int index_load(Index *idx, const char *path) {
    struct TermNode *head;

    if (idx == NULL) {
        return 0;
    }
    head = load_index(path);
    if (head == NULL) {
        return 0;
    }
    index_free(idx);
    idx->head = head;
    idx->term_count = count_unique_terms(head);
    idx->posting_count = count_total_postings(head);
    return 1;
}
