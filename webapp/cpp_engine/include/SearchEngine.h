#pragma once
#include "InvertedIndex.h"
#include "Trie.h"
#include "Ranker.h"
#include "BooleanSearch.h"
#include "Analytics.h"
#include "Indexer.h"
#include <string>
#include <vector>

// =============================================
//  SEARCH ENGINE  (Facade - ties everything together)
// =============================================
class SearchEngine {
public:
    SearchEngine();

    // --- Document Management ---
    bool addDocument(const std::string& filename);
    void addFolder(const std::string& path, int threads = 4);

    // --- Search Modes ---
    void search(const std::string& query);            // TF-IDF ranked search
    void booleanSearch(const std::string& query);     // AND / OR / NOT
    void autocomplete(const std::string& prefix);     // Trie prefix suggestions
    void spellCheck(const std::string& word);         // Edit distance correction

    // --- Analytics ---
    void showStats();
    void showTopSearches(int k = 10);

    // --- REPL ---
    void run();  // interactive command loop

    // --- JSON API mode (used by the Flask backend / web interface) ---
    // These reuse the exact same indexing/ranking/trie logic above.
    // They just return a JSON string instead of printing to the console.
    std::string searchJson(const std::string& query, int k = 10);
    std::string autocompleteJson(const std::string& prefix, int k = 8);
    std::string spellCheckJson(const std::string& word);
    std::string statsJson();

private:
    InvertedIndex index;
    Trie wordTrie;
    Analytics analytics;
    Indexer indexer;
    Ranker ranker;
    BooleanSearch boolSearch;

    void printBanner();
    void printHelp();
    void handleCommand(const std::string& line);
    std::vector<std::string> parseQueryTerms(const std::string& query);
    bool isBooleanQuery(const std::string& query) const;
};
