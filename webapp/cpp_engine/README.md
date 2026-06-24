# Mini Search Engine — C++ (All 10 Phases)

A terminal-based search engine built from scratch in C++17, implementing every
phase from basic inverted index to multi-threaded indexing and TF-IDF ranking.

---

## Project Structure

```
search_engine/
├── include/
│   ├── Trie.h           — Trie (autocomplete + spell correction)
│   ├── InvertedIndex.h  — Inverted index with posting lists
│   ├── Ranker.h         — TF-IDF ranking with heap
│   ├── BooleanSearch.h  — AND / OR / NOT search
│   ├── Analytics.h      — Query stats & top searches (heap)
│   ├── Indexer.h        — Single + multi-threaded indexer
│   ├── TextUtils.h      — Tokenizer, stemmer, stop words
│   └── SearchEngine.h   — Facade: ties everything together
├── src/
│   ├── Trie.cpp
│   ├── InvertedIndex.cpp
│   ├── Ranker.cpp
│   ├── BooleanSearch.cpp
│   ├── Analytics.cpp
│   ├── Indexer.cpp
│   ├── TextUtils.cpp
│   ├── SearchEngine.cpp
│   └── main.cpp
├── data/                — Sample documents
├── Makefile
└── README.md
```

---

## DSA Used (per Phase)

| Phase | Feature              | DSA                                     |
|-------|---------------------|-----------------------------------------|
| 1     | Basic Search         | Inverted Index, Hash Map, Posting Lists |
| 2     | Ranked Results       | TF-IDF, Min-Heap, Priority Queue        |
| 3     | Autocomplete         | Trie (prefix traversal)                 |
| 4     | Spell Correction     | Trie + Edit Distance DP (O(m×n))        |
| 5     | Search Snippets      | Position-aware Posting Lists            |
| 6     | Boolean Search       | Set Intersection/Union/Difference       |
| 7     | Top Searches         | Hash Map + Min-Heap                     |
| 8     | Stats Dashboard      | Aggregation, Timing                     |
| 9     | Multi-threaded Index | Threads, Mutex, Atomic                  |
| 10    | Personal Search      | All of the above on your own files      |

---

## Build

```bash
# Requires: g++ with C++17 support
make

# Or directly:
g++ -std=c++17 -O2 -Iinclude src/*.cpp -o searchengine -lstdc++fs -lpthread
```

---

## Run

```bash
./searchengine
```

Or pre-load documents:
```bash
./searchengine data/doc1.txt data/doc2.txt data/doc3.txt
```

---

## Commands

```
ADD_DOCUMENT <file>       Index a .txt file
ADD_FOLDER   <dir>        Index all .txt files (4 threads)

SEARCH <query>            TF-IDF ranked search with snippets
SEARCH <t1> AND <t2>      Boolean AND
SEARCH <t1> OR  <t2>      Boolean OR
SEARCH <t1> NOT <t2>      Boolean NOT

AUTOCOMPLETE <prefix>     Top suggestions from Trie
SPELLCHECK   <word>       Edit distance spell correction

TOP_SEARCHES              Most searched queries (heap)
STATS                     Index + performance stats
SHOW_INDEX                Display inverted index (first 30 terms)
HELP                      Help menu
EXIT / QUIT               Exit
```

---

## Example Session

```
> ADD_DOCUMENT data/doc1.txt
  Document added: doc1.txt (doc_id=0)

> SEARCH graph
  SEARCH RESULTS for: "graph"
  Found 2 result(s) in 0.120 ms
  1. doc1.txt  [Score: 0.2639]
     "...[[graphs]] fundamental data structures computer science..."
  2. doc2.txt  [Score: 0.0440]
     "...[[graph]] algorithms combined dynamic programming..."

> SEARCH graph AND dp
  BOOLEAN SEARCH: "graph AND dp"
  1 document(s) matched:
  1. doc2.txt

> AUTOCOMPLETE gr
  1. graph  (searched 3 times)
  2. graphs  (searched 2 times)

> SPELLCHECK algorithim
  Did you mean: "algorithm" ?
  Showing results for "algorithm"...

> STATS
  Documents Indexed  : 6
  Unique Words       : 233
  Queries Processed  : 5
  Avg Search Time    : 0.053 ms

> TOP_SEARCHES
  1. graph    (3 times)
  2. algorithm (2 times)
```

---

## Key Implementation Details

### Inverted Index
- `term → [(docId, termFreq, [positions]), ...]`
- Positions stored for snippet extraction
- Stemmed tokens also indexed for fuzzy matching

### TF-IDF Formula
```
TF  = termFreq / docLength
IDF = log((N+1) / (df+1)) + 1   (smoothed)
Score = Σ TF * IDF for each query term
```

### Spell Correction
- Edit Distance DP in O(m × n)
- Searches all Trie words within edit distance ≤ 2
- Length filter prunes candidates early

### Multi-threading
- Files split evenly across N threads (default 4)
- `std::mutex` protects the shared index
- `std::atomic<int>` for thread-safe doc ID counter

---

## Extend It (Ideas)

- Add PDF/DOCX parsing (Phase 10 killer feature)
- Persist index to disk (serialize with binary I/O)
- Phrase search: `SEARCH "graph algorithm"`
- Field search: `SEARCH title:graph`
- PageRank-style link scoring
- Wildcard search: `SEARCH algo*`
