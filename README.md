# Document Search and Information Retrieval System in C

COMP1028 Programming and Algorithms (Autumn 2026) — Group Coursework  
**Group:** The Eagle

## 1. Overview

This project implements a menu-driven Document Search and Information Retrieval System in standard C (C11) without any external libraries or AI/ML frameworks. The system loads a collection of `.txt` documents, normalizes and tokenizes text, constructs a linked-list inverted index in memory, supports single-term and multi-term keyword queries with deterministic relevance ranking, saves persistent index and report files, and benchmarks inverted-index search against a baseline linear scan.

## 2. Team Members and Module Responsibilities

| Member | Student ID | Module / Responsibility | Main Files |
| :--- | :--- | :--- | :--- |
| LI.JUNDA | 20779371 | Console Menu, Statistics Report & Benchmarking | `main.c`, `types.h`, `report.h`, `report.c`, `benchmark.h`, `benchmark.c` |
| Vincent Tan | 20900759 | Tokenization, Normalization & Stopword Filtering (standalone module) | `tokenizer/tokenizer.h`, `tokenizer/tokenizer.c`, `tokenizer/test_tokenizer.c` |
| CHEN ZIKANG | 20847810 | Document Input & Folder Scanning | `document.c` |
| CAO XINYU | 20903801 | Inverted Index Construction, Lookup & File Persistence | `index.h`, `index.c`, `test_index.c` |
| TAO YOURAN | 20853007 | Query Retrieval, Relevance Scoring & Ranking | `search.h`, `search.c` |

## 3. Project Structure

- `types.h` — Shared data structures (`Document`, `Collection`, `Index`, `Score`, `SearchResult`) and size constants.
- `document.c` — Scans a specified directory (including sub-folders) for text files, assigns unique document IDs, and reads each document's terms. It also contains the tokenizer used by the main program: text is converted to lowercase and split into alphanumeric tokens, and the same rules are applied to search queries.
- `index.h` / `index.c` — Builds a two-level dynamic linked-list inverted index (`TermNode` outer list and `Record` inner list), supports term lookup and index statistics, saves/reloads the index file (`index.dat`), and frees all dynamically allocated memory.
- `search.h` / `search.c` — Processes single-term and multi-term queries, accumulates term-frequency relevance scores, and sorts matching documents.
- `report.h` / `report.c` — Prints Top-K ranked search results, exports collection/index statistics and query results to `report.txt`, and computes Precision@K, Recall@K and MRR when the query matches a category folder name.
- `benchmark.h` / `benchmark.c` — Measures and compares query execution time and throughput between baseline linear scan and inverted-index search, checks that both return the same results, and saves the output to `benchmark.txt`.
- `main.c` — Interactive console menu and user input validation.
- `test_index.c` — Standalone unit test suite for inverted index insertion, lookup, statistics, invalid inputs, and file persistence.
- `tokenizer/` — Standalone tokenizer module with stopword filtering and its unit tests (see Section 7). It is a standalone module, not linked into `search.exe`.

## 4. Compilation and Execution

Requires any standard C compiler supporting C11 (e.g. `gcc` or `clang` on Windows MinGW, macOS, or Linux).

### Build and run the main search engine

```bash
gcc -Wall -Wextra -std=c11 main.c document.c index.c search.c report.c benchmark.c -o search.exe
search.exe
```
*(On macOS/Linux, use `-o search` and run `./search`.)*

Do not add `tokenizer/tokenizer.c` to this command: it defines its own `tokenize_query()`, which would clash with the one in `document.c`.

### Build and run the inverted index unit tests

```bash
gcc -Wall -Wextra -std=c11 index.c test_index.c -o test_index
./test_index
```

### Notes

- Place the dataset folder (e.g. `bbcsport`) next to `search.exe` and enter `bbcsport` at the `Folder:` prompt, or enter the full path.
- The folder path must not contain non-English (e.g. Chinese) characters; otherwise the folder cannot be opened.
- Building the index for the full BBC Sport collection takes several seconds.

## 5. Console Menu Guide

```text
1 Load Collection
2 Build Index
3 Show Statistics
4 Search
5 View Document
6 Save Report
7 Benchmark
8 Save Index
9 Load Index
0 Exit
```

1. **Load Collection (`1`)**: Enter the path to a folder containing `.txt` documents. Sub-folders are scanned as well.
2. **Build Index (`2`)**: Construct the inverted index in memory and display build time (ms), unique terms, and total postings.
3. **Show Statistics (`3`)**: View total documents, total terms, unique indexed terms, posting count, index build time, and the term counts of the first 20 documents.
4. **Search (`4`)**: Enter a keyword query (single or multiple words) and `Top K` (default `10`) to display ranked documents with their ID, path, score, and matched terms.
5. **View Document (`5`)**: Enter a Document ID to display its ID, file path, and full contents.
6. **Save Report (`6`)**: Write collection statistics, index statistics, and the latest search results to `report.txt`.
7. **Benchmark (`7`)**: Enter the number of repeats (default `20`). Compares average/worst-case query time and queries/second between linear scan and inverted-index search (using `queries.txt` if present, otherwise built-in test queries), and saves the output to `benchmark.txt`.
8. **Save Index (`8`)**: Save the current inverted index to `index.dat`.
9. **Load Index (`9`)**: Reload an inverted index from a file (default `index.dat`) without re-reading the documents.
10. **Exit (`0`)**: Release all dynamically allocated memory and exit.

## 6. Relevance Scoring and File Formats

### Relevance Scoring Formula
Duplicate query terms are removed after query normalization. For a document `d` and normalized unique query terms `Q`:

`score(d, Q) = sum of frequency(t, d) for each matched term t in Q`

Matching documents are sorted by **score in descending order**, with ties broken deterministically by **document ID in ascending order**.

### Persistent Index Format (`index.dat`)
Plain-text format written with `fprintf` and reloaded with `fscanf`:

```text
INDEX_V1 <unique_term_count>
<term_length> <term> <posting_count> <doc_id_1> <freq_1> <doc_id_2> <freq_2> ...
```

- Line 1 stores the `"INDEX_V1"` header tag and the total number of unique indexed terms.
- Each following line stores the length of one unique term, the term itself, the number of documents containing it, and its `<doc_id> <frequency>` pairs.

### Output Files (`report.txt` and `benchmark.txt`)
- `report.txt`: Collection and index summary statistics, per-document CSV table (`doc_id,filename,term_count`), and the ranked results of the latest search (`rank,doc_id,filename,path,score,matched`).
- `benchmark.txt`: Index build time, number of repeats, per-query average latency (ms) for linear scan vs. inverted index, a result consistency check (`same`/`DIFFER`), retrieval quality (Precision@K, Recall@K, MRR) where applicable, worst-case latency, and throughput (queries/sec).

## 7. Tokenizer Module (standalone)

The `tokenizer/` folder contains a standalone tokenizer module written by Vincent Tan. It is a standalone module, not linked into `search.exe`; the main program uses the simpler tokenizer in `document.c`.

Features: lowercase conversion, alphanumeric token extraction, stopword filtering (66 common English words), minimum token length (2 characters), newsgroup mail-header skipping, and total/unique term counting.

### Compile and run the unit tests

```bash
cd tokenizer
gcc -Wall -Wextra -std=c11 test_tokenizer.c tokenizer.c -o test_tokenizer.exe
test_tokenizer.exe
```

Expected output:

```text
All tests passed
```
