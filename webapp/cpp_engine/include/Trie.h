#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <climits>

// =============================================
//  TRIE - for Autocomplete & Spell Correction
// =============================================
struct TrieNode {
    std::unordered_map<char, std::unique_ptr<TrieNode>> children;
    bool isEnd = false;
    int frequency = 0;  // how often this word was searched
};

class Trie {
public:
    Trie() : root(std::make_unique<TrieNode>()) {}

    void insert(const std::string& word, int freq = 1);
    bool search(const std::string& word) const;
    bool startsWith(const std::string& prefix) const;

    // Returns top-k autocomplete suggestions for a prefix
    std::vector<std::pair<std::string, int>> autocomplete(const std::string& prefix, int k = 5) const;

    // Edit distance for spell correction
    static int editDistance(const std::string& a, const std::string& b);

    // Returns closest word in trie to the query
    std::string spellCorrect(const std::string& word, int maxDist = 2) const;

    // Collect all words
    std::vector<std::string> getAllWords() const;

private:
    std::unique_ptr<TrieNode> root;

    void collectWords(const TrieNode* node, const std::string& prefix,
                      std::vector<std::pair<std::string, int>>& results) const;

    void collectAllWords(const TrieNode* node, const std::string& prefix,
                         std::vector<std::string>& results) const;
};
