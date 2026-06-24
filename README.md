# Search Engine — Web Interface

A web frontend (HTML/CSS/JS + Flask) wrapped around your original C++ search
engine. The C++ code does all the real work — inverted index, TF-IDF
ranking, trie autocomplete, boolean search. Flask is only a bridge between
the browser and the compiled binary. A Wikipedia API call adds a short
summary of the searched term alongside your engine's results.

## How it works, in one sentence

Browser → Flask (`app.py`) → runs `./searchengine --json ...` as a
subprocess → reads the JSON it prints → sends that (plus a Wikipedia
summary) back to the browser as one response.

Nothing about your indexing, ranking, or trie logic changed. Three things
were added to the C++ side, all purely additive:

1. `SearchEngine::searchJson()` / `autocompleteJson()` / `spellCheckJson()` /
   `statsJson()` in `SearchEngine.cpp` — these call the exact same
   `ranker.rank()`, `boolSearch.execute()`, `wordTrie.autocomplete()` etc.
   you already had, but build a JSON string instead of printing formatted
   text.
2. A `--json` flag in `main.cpp` — runs one action, prints one line of
   JSON, exits. Your original interactive `run()` REPL mode still works
   exactly as before if you run the binary with no flags.
3. Output from `addFolder()` is temporarily silenced during `--json` mode
   (redirecting `std::cout` to a throwaway buffer) so stdout contains only
   the JSON Flask needs to parse. `Indexer.cpp` itself was not touched.

## Setup

### 1. Build the C++ engine

```bash
cd webapp/cpp_engine
make
```

This produces `webapp/cpp_engine/searchengine`. Sanity check it directly:

```bash
./searchengine --folder data --json search "graph"
```

You should see one line of JSON.

### 2. Install Python dependencies

```bash
pip install flask requests
```

### 3. Run the web server

```bash
cd webapp
python3 app.py
```

Open **http://127.0.0.1:5000** in your browser.

## Project structure

```
webapp/
  app.py                  Flask backend — the bridge to your C++ binary
  templates/index.html    Page structure
  static/style.css        Styling
  static/app.js           Calls /api/search etc. and renders the response
  cpp_engine/              Your original C++ project (+ JSON mode added)
    src/, include/, data/, Makefile
```

## API endpoints (what app.py exposes)

| Endpoint              | What it does                                            |
|-----------------------|----------------------------------------------------------|
| `GET /api/search?q=`      | Runs the C++ engine's search, plus a Wikipedia summary |
| `GET /api/autocomplete?q=`| Runs the C++ engine's trie autocomplete                |
| `GET /api/spellcheck?q=`  | Runs the C++ engine's spell correction                  |
| `GET /api/stats`          | Index size / term count from the C++ engine             |

## Talking about this project in an interview

A clean way to describe the architecture:
"The search logic — inverted index, TF-IDF ranking, trie-based autocomplete
and spell correction — is implemented in C++ exactly as in the original
CLI version. I added a thin Flask layer that runs the compiled binary as a
subprocess with a `--json` flag, so the same engine that powers the
terminal version also powers a web UI, without rewriting any of the core
algorithms in another language. I also integrated the Wikipedia REST API
to show a short summary of the searched term alongside the engine's
results."

That sentence alone demonstrates: systems thinking (process boundaries,
not just code), respect for your original DSA work, and real API
integration experience.

## Notes

- If `/api/search` ever returns `"wikipedia": null`, that's expected when
  no Wikipedia page matches the query (or you're offline) — the search
  results from your C++ engine still work independently.
- The Flask dev server (`debug=True`) is fine for local demos; don't
  deploy it to the public internet as-is.
