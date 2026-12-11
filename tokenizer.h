#ifndef TOKENIZER_H
#define TOKENIZER_H

#include <stddef.h>

/* Buffer size of one term (including '\0'). Longer words are truncated
   to TOKEN_MAX_LEN-1 characters. */
#define TOKEN_MAX_LEN 64

/* Tokens shorter than this are discarded (e.g. "t" from "don't"). */
#define TOKEN_MIN_LEN 2

/* Document-level / collection-level term statistics. */
typedef struct TokenStats {
    long total_terms;   /* kept tokens, duplicates included */
    long unique_terms;  /* number of distinct terms */
} TokenStats;

/* ---- Low level: one token ---- */

/* Get the next raw token from *p (lowercase, '\0'-terminated, unfiltered).
   Returns 1 and advances *p on success; 0 at end of text or invalid args.
   Typical use when building the index:

       const char *p = text;
       char tok[TOKEN_MAX_LEN];
       while (next_token(&p, tok, sizeof tok)) {
           if (!token_keep(tok)) continue;
           ... use tok ...
       }
*/
int next_token(const char **p, char *out, size_t cap);

/* ---- Filtering rules (shared by indexing and querying) ---- */

int is_stopword(const char *word);   /* word must already be lowercase */
int token_keep(const char *word);    /* length >= TOKEN_MIN_LEN and not a stopword -> 1 */

/* ---- Document processing ---- */

/* Count total / unique terms of text. Returns 0 on success,
   -1 invalid arguments, -2 out of memory. */
int tokenizer_count_stats(const char *text, TokenStats *stats);

/* Optional: skip a newsgroup-style mail header (everything before the first
   blank line). Returns text unchanged if no header is detected.
   The result points inside text; do not free it. */
const char *skip_header(const char *text);

/* ---- Query processing ---- */

/* Split query into normalized terms: terms[0..return-1], at most max_terms.
   Returns >= 0 term count (0 = nothing searchable); < 0 invalid arguments.
   Does NOT remove duplicates (search.c does that). */
int tokenize_query(const char *query, char terms[][TOKEN_MAX_LEN], int max_terms);

#endif