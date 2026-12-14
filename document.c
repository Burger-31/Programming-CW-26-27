#include <stdio.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <ctype.h>
#include "types.h"

struct Literature {
    int id;
    char filename[256];
    char filepath[512];
};

char folderPath[256] = "D:/corse_work/core_math/20_newsgroups";

struct Literature *literature = NULL;
int count = 0;
static size_t literatureCapacity = 0;

static void fail_scanning(void) {
    free(literature);
    literature = NULL;
    literatureCapacity = 0;
    count = -1;
}

static int add_literature(int id, const char *filename, const char *filepath) {
    struct Literature *grown;
    size_t newCapacity;

    if (count == INT_MAX) {
        return 0;
    }

    if ((size_t)count >= literatureCapacity) {
        if (literatureCapacity == 0) {
            newCapacity = 64;
        } else if (literatureCapacity > (size_t)INT_MAX / 2) {
            newCapacity = INT_MAX;
        } else {
            newCapacity = literatureCapacity * 2;
        }

        grown = realloc(literature, newCapacity * sizeof(*literature));
        if (grown == NULL) {
            return 0;
        }

        literature = grown;
        literatureCapacity = newCapacity;
    }

    literature[count].id = id;

    snprintf(literature[count].filename,
             sizeof(literature[count].filename),
             "%s", filename);

    snprintf(literature[count].filepath,
             sizeof(literature[count].filepath),
             "%s", filepath);

    count++;
    return 1;
}

void scanning(char *folderPath, int *id) {
    DIR *folder;
    struct dirent *entry;

    if (count < 0) {
        return;
    }

    folder = opendir(folderPath);
    if (folder == NULL) {
        printf("Cannot open folder: %s\n", folderPath);
        fail_scanning();
        return;
    }

    while ((entry = readdir(folder)) != NULL) {
        char path[512];
        DIR *subfolder;
        int written;

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        written = snprintf(path, sizeof(path), "%s/%s",
                           folderPath, entry->d_name);

        if (written < 0 || (size_t)written >= sizeof(path)) {
            printf("Skipping path that is too long.\n");
            continue;
        }

        subfolder = opendir(path);
        if (subfolder != NULL) {
            closedir(subfolder);
            scanning(path, id);

            if (count < 0) {
                closedir(folder);
                return;
            }
        } else {
            if (!add_literature(*id, entry->d_name, path)) {
                printf("Not enough memory to store the file list.\n");
                fail_scanning();
                closedir(folder);
                return;
            }

            (*id)++;
        }
    }

    closedir(folder);
}

void reading(void) {
    int readid;
    char line[1024];

    printf("Enter document ID: ");
    if (scanf("%d", &readid) != 1) {
        int ch;

        printf("Invalid document ID.\n");

        /* Clear the rest of the invalid input line. */
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
        return;
    }

    if (readid < 1 || readid > count) {
        printf("No document found with that ID.\n");
        return;
    }

    FILE *file = fopen(literature[readid - 1].filepath, "r");
    if (file == NULL) {
        printf("Cannot open document: %s\n",
               literature[readid - 1].filepath);
        return;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        fputs(line, stdout);
    }

    if (ferror(file)) {
        printf("\nError while reading the document.\n");
    }

    fclose(file);
}

int document_demo_main(void){
    int id = 1;

    scanning(folderPath, &id);
    reading();

    return 0;
}

static int is_token_char(unsigned char ch) {
    return isalnum(ch) != 0;
}

static int push_term(char ***terms, int *count_terms, int *cap, const char *word) {
    char **grown;
    char *copy;

    if (*count_terms == *cap) {
        int next_cap = *cap == 0 ? 16 : *cap * 2;
        grown = realloc(*terms, (size_t)next_cap * sizeof(char *));
        if (grown == NULL) {
            return 0;
        }
        *terms = grown;
        *cap = next_cap;
    }
    copy = malloc(strlen(word) + 1);
    if (copy == NULL) {
        return 0;
    }
    strcpy(copy, word);
    (*terms)[*count_terms] = copy;
    (*count_terms)++;
    return 1;
}

static int read_terms(const char *path, char ***terms, int *count_terms) {
    FILE *file = fopen(path, "r");
    char word[MAX_TERM_LEN];
    int length = 0;
    int cap = 0;
    int ch;

    *terms = NULL;
    *count_terms = 0;
    if (file == NULL) {
        return 2;
    }
    while ((ch = fgetc(file)) != EOF) {
        if (is_token_char((unsigned char)ch)) {
            if (length < MAX_TERM_LEN - 1) {
                word[length++] = (char)tolower((unsigned char)ch);
            }
        } else if (length > 0) {
            word[length] = '\0';
            if (!push_term(terms, count_terms, &cap, word)) {
                fclose(file);
                return 0;
            }
            length = 0;
        }
    }
    if (length > 0) {
        word[length] = '\0';
        if (!push_term(terms, count_terms, &cap, word)) {
            fclose(file);
            return 0;
        }
    }
    fclose(file);
    return 1;
}

static void free_document_terms(Document *doc) {
    int i;

    if (doc->terms == NULL) {
        doc->term_count = 0;
        return;
    }
    for (i = 0; i < doc->term_count; i++) {
        free(doc->terms[i]);
    }
    free(doc->terms);
    doc->terms = NULL;
    doc->term_count = 0;
}

void collection_free(Collection *col) {
    int i;

    free(literature);
    literature = NULL;
    literatureCapacity = 0;
    count = 0;

    if (col == NULL) {
        return;
    }
    if (col->docs != NULL) {
        for (i = 0; i < col->doc_count; i++) {
            free_document_terms(&col->docs[i]);
        }
        free(col->docs);
    }
    col->docs = NULL;
    col->doc_count = 0;
}

int tokenize_query(const char *text, char terms[][MAX_TERM_LEN], int max_terms) {
    int count_terms = 0;
    int length = 0;
    char word[MAX_TERM_LEN];
    int i;

    if (text == NULL || terms == NULL || max_terms <= 0) {
        return -1;
    }
    for (i = 0; ; i++) {
        unsigned char ch = (unsigned char)text[i];
        if (is_token_char(ch)) {
            if (length < MAX_TERM_LEN - 1) {
                word[length++] = (char)tolower(ch);
            }
        } else if (length > 0) {
            word[length] = '\0';
            if (count_terms < max_terms) {
                strcpy(terms[count_terms], word);
                count_terms++;
            }
            length = 0;
        }
        if (ch == '\0') {
            break;
        }
    }
    return count_terms;
}

int collection_load(Collection *col, const char *folder) {
    int id = 1;
    int i;

    if (col == NULL || folder == NULL || folder[0] == '\0') {
        return 0;
    }
    collection_free(col);
    count = 0;
    scanning((char *)folder, &id);
    if (count <= 0) {
        return 0;
    }
    col->docs = calloc((size_t)count, sizeof(Document));
    if (col->docs == NULL) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        Document *doc = &col->docs[col->doc_count];
        doc->id = literature[i].id;
        strncpy(doc->filename, literature[i].filename, MAX_NAME_LEN - 1);
        doc->filename[MAX_NAME_LEN - 1] = '\0';
        strncpy(doc->filepath, literature[i].filepath, MAX_PATH_LEN - 1);
        doc->filepath[MAX_PATH_LEN - 1] = '\0';
        int read_rc = read_terms(doc->filepath, &doc->terms, &doc->term_count);
        if (read_rc == 0) {
            collection_free(col);
            return 0;
        }
        if (read_rc == 2) {
            printf("Cannot open %s\n", doc->filepath);
            continue;
        }
        col->doc_count++;
    }
    if (col->doc_count <= 0) {
        collection_free(col);
        return 0;
    }
    return 1;
}