/* types.h */
#ifndef TYPES_H
#define TYPES_H

#define MAX_TERM_LEN 64
#define MAX_NAME_LEN 260
#define MAX_PATH_LEN 512
#define MAX_QUERY_TERMS 32
#define MAX_MATCHED_LEN 256

typedef struct {
    int id;
    char filename[MAX_NAME_LEN];
    char filepath[MAX_PATH_LEN];
    char **terms;
    int term_count;
} Document;

typedef struct {
    Document *docs;
    int doc_count;
} Collection;

struct TermNode;

typedef struct {
    struct TermNode *head;
    int term_count;
    int posting_count;
} Index;

typedef struct {
    int doc_id;
    int score;
    int matched_terms;
    char matched[MAX_MATCHED_LEN];
} Score;

typedef struct {
    Score *items;
    int count;
} SearchResult;

#endif
