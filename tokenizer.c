#include "tokenizer.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Stopwords: a fixed, documented list checked with a simple loop      */
/* ------------------------------------------------------------------ */
static const char *const STOPWORDS[] = {
    "a", "about", "after", "all", "also", "an", "and", "any", "are", "as",
    "at", "be", "been", "but", "by", "can", "could", "did", "do", "for",
    "from", "had", "has", "have", "he", "her", "his", "how", "i", "if",
    "in", "into", "is", "it", "its", "no", "not", "of", "on", "or",
    "our", "she", "so", "than", "that", "the", "their", "them", "then",
    "there", "these", "they", "this", "to", "was", "we", "were", "what",
    "when", "which", "who", "will", "with", "would", "you", "your"
};
#define STOPWORD_COUNT (sizeof(STOPWORDS) / sizeof(STOPWORDS[0]))

int is_stopword(const char *word)
{
    size_t i;

    if (word == NULL) {
        return 0;
    }
    for (i = 0; i < STOPWORD_COUNT; ++i) {
        if (strcmp(word, STOPWORDS[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int token_keep(const char *word)
{
    if (word == NULL || strlen(word) < TOKEN_MIN_LEN) {
        return 0;
    }
    return !is_stopword(word);
}

/* ------------------------------------------------------------------ */
/* One token                                                           */
/* ------------------------------------------------------------------ */
int next_token(const char **p, char *out, size_t cap)
{
    const char *s;
    size_t n = 0;

    if (p == NULL || *p == NULL || out == NULL || cap == 0) {
        return 0;
    }

    s = *p;

    /* Skip separators; cast to unsigned char so non-ASCII bytes do not
       cause undefined behaviour in isalnum. */
    while (*s != '\0' && !isalnum((unsigned char)*s)) {
        ++s;
    }

    if (*s == '\0') {
        *p = s;
        out[0] = '\0';
        return 0;
    }

    /* Collect consecutive alphanumerics, lowercase them. Over-long words are
       truncated but the remaining characters are still consumed. */
    while (*s != '\0' && isalnum((unsigned char)*s)) {
        if (n + 1 < cap) {
            out[n++] = (char)tolower((unsigned char)*s);
        }
        ++s;
    }

    out[n] = '\0';
    *p = s;
    return 1;
}

/* ------------------------------------------------------------------ */
/* Document statistics: a linked list remembers the terms seen so far  */
/* ------------------------------------------------------------------ */
typedef struct TermNode {
    char term[TOKEN_MAX_LEN];
    struct TermNode *next;
} TermNode;

static int list_contains(const TermNode *head, const char *term)
{
    const TermNode *node;

    for (node = head; node != NULL; node = node->next) {
        if (strcmp(node->term, term) == 0) {
            return 1;
        }
    }
    return 0;
}

static void list_free(TermNode *head)
{
    while (head != NULL) {
        TermNode *next = head->next;
        free(head);
        head = next;
    }
}

int tokenizer_count_stats(const char *text, TokenStats *stats)
{
    TermNode *head = NULL;
    const char *p = text;
    char token[TOKEN_MAX_LEN];
    int status = 0;

    if (text == NULL || stats == NULL) {
        return -1;
    }

    stats->total_terms = 0;
    stats->unique_terms = 0;

    while (next_token(&p, token, sizeof(token))) {
        if (!token_keep(token)) {
            continue;
        }

        ++stats->total_terms;

        if (!list_contains(head, token)) {
            TermNode *node = (TermNode *)malloc(sizeof(TermNode));
            if (node == NULL) {
                status = -2;
                break;
            }
            memcpy(node->term, token, strlen(token) + 1);
            node->next = head;
            head = node;
            ++stats->unique_terms;
        }
    }

    list_free(head);
    return status;
}

const char *skip_header(const char *text)
{
    const char *line_end;
    const char *p;

    if (text == NULL) {
        return text;
    }

    /* First line of a header looks like "Xxx: ..."; no colon -> no header. */
    line_end = strchr(text, '\n');
    if (line_end == NULL || memchr(text, ':', (size_t)(line_end - text)) == NULL) {
        return text;
    }

    /* Find the first blank line (also handles \r\n). */
    p = text;
    while ((line_end = strchr(p, '\n')) != NULL) {
        if (line_end == p || (line_end == p + 1 && *p == '\r')) {
            return line_end + 1;
        }
        p = line_end + 1;
    }

    return text;   /* no blank line at all: do not cut anything */
}

/* ------------------------------------------------------------------ */
/* Query processing                                                    */
/* ------------------------------------------------------------------ */
int tokenize_query(const char *query, char terms[][TOKEN_MAX_LEN], int max_terms)
{
    const char *p = query;
    char token[TOKEN_MAX_LEN];
    int count = 0;

    if (query == NULL || terms == NULL || max_terms < 0) {
        return -1;
    }

    while (count < max_terms && next_token(&p, token, sizeof(token))) {
        if (!token_keep(token)) {
            continue;
        }
        memcpy(terms[count], token, strlen(token) + 1);
        ++count;
    }

    return count;
}