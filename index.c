#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "index.h"

// Helper function to create a new Record node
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

// Insert a word and document ID into the inverted index
struct TermNode* insert_word(struct TermNode *head, const char *word, int doc_id) {
    if (word == NULL || word[0] == '\0' || doc_id < 0) {
        return head;
    }

    struct TermNode *curr = head;

    // Check if the word is already in the outer list
    while (curr != NULL) {
        if (strcmp(curr->word, word) == 0) {
            struct Record *rec = curr->records;

            // Check if this document is already in the inner list
            while (rec != NULL) {
                if (rec->doc_id == doc_id) {
                    rec->freq++;
                    return head;
                }
                rec = rec->next;
            }

            // Same word, new document: add a new Record at the front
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

    // New word: create a new TermNode at the front of the list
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

// Find a word in the index and return its Record list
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

// Count total number of unique words in the index
int count_unique_terms(struct TermNode *head) {
    int count = 0;
    struct TermNode *curr = head;

    while (curr != NULL) {
        count++;
        curr = curr->next;
    }

    return count;
}

// Count total number of Record nodes across all words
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

// Count how many documents contain the given word
int get_doc_freq(struct TermNode *head, const char *word) {
    struct Record *rec = search_word(head, word);
    int df = 0;

    while (rec != NULL) {
        df++;
        rec = rec->next;
    }

    return df;
}

// Print summary statistics of the index
void print_index_stats(struct TermNode *head) {
    int unique_terms = count_unique_terms(head);
    int total_postings = count_total_postings(head);
    double avg_postings = 0.0;

    if (unique_terms > 0) {
        avg_postings = (double)total_postings / unique_terms;
    }

    printf("=== Inverted Index Statistics ===\n");
    printf("Unique indexed terms : %d\n", unique_terms);
    printf("Total posting entries: %d\n", total_postings);
    printf("Avg postings / term  : %.2f\n", avg_postings);
}

// Save the inverted index to a plain text file
// File format:
//   Line 1: INDEX <term_count>
//   Each next line: <word> <record_count> <doc_id1> <freq1> <doc_id2> <freq2> ...
int save_index(struct TermNode *head, const char *filename) {
    if (head == NULL || filename == NULL || filename[0] == '\0') {
        return 0;
    }

    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        return 0;
    }

    int term_count = count_unique_terms(head);
    fprintf(fp, "INDEX %d\n", term_count);

    struct TermNode *curr = head;
    while (curr != NULL) {
        int rec_count = 0;
        struct Record *rec = curr->records;
        while (rec != NULL) {
            rec_count++;
            rec = rec->next;
        }

        fprintf(fp, "%s %d", curr->word, rec_count);

        rec = curr->records;
        while (rec != NULL) {
            fprintf(fp, " %d %d", rec->doc_id, rec->freq);
            rec = rec->next;
        }
        fprintf(fp, "\n");

        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

// Reload the inverted index from a saved text file
struct TermNode* load_index(const char *filename) {
    if (filename == NULL || filename[0] == '\0') {
        return NULL;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        return NULL;
    }

    char header[16];
    int term_count = 0;

    // Check file header and number of terms
    if (fscanf(fp, "%15s %d", header, &term_count) != 2) {
        fclose(fp);
        return NULL;
    }
    if (strcmp(header, "INDEX") != 0 || term_count <= 0) {
        fclose(fp);
        return NULL;
    }

    struct TermNode *head = NULL;
    struct TermNode *term_tail = NULL;
    char word_buf[256];

    for (int i = 0; i < term_count; i++) {
        int rec_count = 0;
        if (fscanf(fp, "%255s %d", word_buf, &rec_count) != 2 || rec_count <= 0) {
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

        new_term->word = malloc(strlen(word_buf) + 1);
        if (new_term->word == NULL) {
            free(new_term);
            free_index(head);
            fclose(fp);
            return NULL;
        }
        strcpy(new_term->word, word_buf);
        new_term->records = NULL;
        new_term->next = NULL;

        // Append to the end of outer list to keep the original order
        if (head == NULL) {
            head = new_term;
            term_tail = new_term;
        } else {
            term_tail->next = new_term;
            term_tail = new_term;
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

// Print all terms and their posting lists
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

// Free all dynamically allocated memory in the index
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

// =====================================================================
// Group integration functions (using shared structs in types.h)
// =====================================================================

// Helper function to create a Posting node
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

// Free all nodes inside the shared Index struct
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

// Insert one term into the shared Index struct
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

// Search for a term in the shared Index and return its Posting list
Posting* index_search(const Index *idx, const char *term) {
    if (idx == NULL || idx->head == NULL || term == NULL || term[0] == '\0') {
        return NULL;
    }

    char word_buf[MAX_TERM_LEN];
    strncpy(word_buf, term, MAX_TERM_LEN - 1);
    word_buf[MAX_TERM_LEN - 1] = '\0';

    TermEntry *curr = idx->head;
    while (curr != NULL) {
        if (strcmp(curr->term, word_buf) == 0) {
            return curr->postings;
        }
        curr = curr->next;
    }

    return NULL;
}

// Build the inverted index from a loaded document Collection (called by main.c)
int index_build(Index *idx, const Collection *col) {
    if (idx == NULL || col == NULL || col->doc_count < 0) {
        return 0;
    }
    if (col->doc_count > 0 && col->docs == NULL) {
        return 0;
    }

    index_free(idx);

    for (int d = 0; d < col->doc_count; d++) {
        Document *doc = &col->docs[d];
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

// Save the shared Index to a file (called by main.c)
int index_save(const Index *idx, const char *path) {
    if (idx == NULL || path == NULL || path[0] == '\0' || idx->term_count < 0) {
        return 0;
    }

    FILE *fp = fopen(path, "w");
    if (fp == NULL) {
        return 0;
    }

    fprintf(fp, "INDEX %d\n", idx->term_count);

    TermEntry *curr = idx->head;
    while (curr != NULL) {
        int rec_count = 0;
        Posting *p = curr->postings;
        while (p != NULL) {
            rec_count++;
            p = p->next;
        }

        fprintf(fp, "%s %d", curr->term, rec_count);

        p = curr->postings;
        while (p != NULL) {
            fprintf(fp, " %d %d", p->doc_id, p->frequency);
            p = p->next;
        }
        fprintf(fp, "\n");

        curr = curr->next;
    }

    fclose(fp);
    return 1;
}

// Load the shared Index from a file (called by main.c)
int index_load(Index *idx, const char *path) {
    if (idx == NULL || path == NULL || path[0] == '\0') {
        return 0;
    }

    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }

    char header[16];
    int term_count = -1;
    if (fscanf(fp, "%15s %d", header, &term_count) != 2) {
        fclose(fp);
        return 0;
    }
    if (strcmp(header, "INDEX") != 0 || term_count < 0) {
        fclose(fp);
        return 0;
    }

    index_free(idx);

    TermEntry *term_tail = NULL;
    char word_buf[MAX_TERM_LEN];

    for (int i = 0; i < term_count; i++) {
        int rec_count = 0;
        if (fscanf(fp, "%63s %d", word_buf, &rec_count) != 2 || rec_count <= 0) {
            index_free(idx);
            fclose(fp);
            return 0;
        }

        TermEntry *new_entry = malloc(sizeof(TermEntry));
        if (new_entry == NULL) {
            index_free(idx);
            fclose(fp);
            return 0;
        }

        strcpy(new_entry->term, word_buf);
        new_entry->postings = NULL;
        new_entry->next = NULL;

        if (idx->head == NULL) {
            idx->head = new_entry;
            term_tail = new_entry;
        } else {
            term_tail->next = new_entry;
            term_tail = new_entry;
        }
        idx->term_count++;

        Posting *post_tail = NULL;
        for (int j = 0; j < rec_count; j++) {
            int doc_id = -1;
            int freq = 0;
            if (fscanf(fp, "%d %d", &doc_id, &freq) != 2 || doc_id < 0 || freq <= 0) {
                index_free(idx);
                fclose(fp);
                return 0;
            }

            Posting *new_p = create_posting(doc_id, freq);
            if (new_p == NULL) {
                index_free(idx);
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
            idx->posting_count++;
        }
    }

    fclose(fp);
    return 1;
}
