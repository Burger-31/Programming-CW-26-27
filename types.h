/* types.h */
#ifndef TYPES_H
#define TYPES_H

#define MAX_TERM_LEN 64
#define MAX_NAME_LEN 260
#define MAX_QUERY_TERMS 32
#define MAX_MATCHED_LEN 256

typedef struct Posting {
    int doc_id;
    int frequency;
    struct Posting *next;
} Posting;

typedef struct TermEntry {
    char term[MAX_TERM_LEN];
    Posting *postings;
    struct TermEntry *next;
} TermEntry;

typedef struct {
    int id;
    char filename[MAX_NAME_LEN];
    char **terms;
    int term_count;
} Document;

typedef struct {
    Document *docs;
    int doc_count;
} Collection;

typedef struct {
    TermEntry *head;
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
