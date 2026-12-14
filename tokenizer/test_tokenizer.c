#include <stdio.h>
#include <string.h>
#include "tokenizer.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL line %d: %s\n", __LINE__, #cond); ++fails; } } while (0)

int main(void)
{
    char t[8][TOKEN_MAX_LEN];
    char longword[201];
    TokenStats st;
    int n;

    /* case + punctuation */
    n = tokenize_query("Renewable ENERGY!", t, 8);
    CHECK(n == 2 && strcmp(t[0], "renewable") == 0 && strcmp(t[1], "energy") == 0);

    /* hyphen */
    n = tokenize_query("renewable-energy", t, 8);
    CHECK(n == 2 && strcmp(t[1], "energy") == 0);

    /* repeated spaces, stopwords, single characters */
    n = tokenize_query("  the   solar   a  ", t, 8);
    CHECK(n == 1 && strcmp(t[0], "solar") == 0);

    /* duplicates are not removed here (search.c does that) */
    n = tokenize_query("energy energy", t, 8);
    CHECK(n == 2);

    /* empty query, punctuation only, NULL */
    CHECK(tokenize_query("", t, 8) == 0);
    CHECK(tokenize_query("!!!???", t, 8) == 0);
    CHECK(tokenize_query(NULL, t, 8) == -1);

    /* max_terms limit */
    CHECK(tokenize_query("solar wind coal gas", t, 2) == 2);

    /* very long word is truncated without crashing */
    memset(longword, 'x', 200);
    longword[200] = '\0';
    n = tokenize_query(longword, t, 8);
    CHECK(n == 1 && strlen(t[0]) == TOKEN_MAX_LEN - 1);

    /* non-ASCII bytes */
    n = tokenize_query("caf\xC3\xA9 \xFF solar", t, 8);
    CHECK(n == 2);

    /* document statistics */
    CHECK(tokenizer_count_stats("Wind energy and solar energy are important", &st) == 0);
    CHECK(st.total_terms == 5 && st.unique_terms == 4);

    /* empty document */
    CHECK(tokenizer_count_stats("", &st) == 0 && st.total_terms == 0 && st.unique_terms == 0);

    /* mail header */
    CHECK(strcmp(skip_header("From: a\nSubject: b\n\nhello world"), "hello world") == 0);
    CHECK(strcmp(skip_header("no header here"), "no header here") == 0);

    printf(fails ? "%d test(s) failed\n" : "All tests passed\n", fails);
    return fails != 0;
}
