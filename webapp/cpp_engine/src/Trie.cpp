#include "Trie.h"
#include <algorithm>
#include <climits>
#include <queue>

void Trie::insert(const std::string& word, int freq) {
    TrieNode* node = root.get();
    for (size_t i = 0; i < word.size(); i++) {
        char c = word[i];
        if (!node->children.count(c)) {
            node->children[c] = std::unique_ptr<TrieNode>(new TrieNode());
        }
        node = node->children[c].get();
    }
    node->isEnd = true;
    node->frequency += freq;
}

bool Trie::search(const std::string& word) const {
    const TrieNode* node = root.get();
    for (size_t i = 0; i < word.size(); i++) {
        char c = word[i];
        std::unordered_map<char, std::unique_ptr<TrieNode>>::const_iterator it
            = node->children.find(c);
        if (it == node->children.end()) return false;
        node = it->second.get();
    }
    return node->isEnd;
}

bool Trie::startsWith(const std::string& prefix) const {
    const TrieNode* node = root.get();
    for (size_t i = 0; i < prefix.size(); i++) {
        char c = prefix[i];
        std::unordered_map<char, std::unique_ptr<TrieNode>>::const_iterator it
            = node->children.find(c);
        if (it == node->children.end()) return false;
        node = it->second.get();
    }
    return true;
}

void Trie::collectWords(const TrieNode* node, const std::string& prefix,
                         std::vector<std::pair<std::string, int>>& results) const {
    if (node->isEnd) {
        results.push_back(std::make_pair(prefix, node->frequency));
    }
    for (std::unordered_map<char, std::unique_ptr<TrieNode>>::const_iterator it
             = node->children.begin(); it != node->children.end(); ++it) {
        collectWords(it->second.get(), prefix + it->first, results);
    }
}

std::vector<std::pair<std::string, int>> Trie::autocomplete(const std::string& prefix, int k) const {
    const TrieNode* node = root.get();
    for (size_t i = 0; i < prefix.size(); i++) {
        char c = prefix[i];
        std::unordered_map<char, std::unique_ptr<TrieNode>>::const_iterator it
            = node->children.find(c);
        if (it == node->children.end()) return std::vector<std::pair<std::string,int>>();
        node = it->second.get();
    }

    std::vector<std::pair<std::string, int>> all;
    collectWords(node, prefix, all);

    std::sort(all.begin(), all.end(),
        [](const std::pair<std::string,int>& a, const std::pair<std::string,int>& b){
            return a.second > b.second;
        });

    if ((int)all.size() > k) all.resize(k);
    return all;
}

int Trie::editDistance(const std::string& a, const std::string& b) {
    int m = (int)a.size(), n = (int)b.size();
    std::vector<std::vector<int>> dp(m+1, std::vector<int>(n+1, 0));
    for (int i = 0; i <= m; i++) dp[i][0] = i;
    for (int j = 0; j <= n; j++) dp[0][j] = j;
    for (int i = 1; i <= m; i++) {
        for (int j = 1; j <= n; j++) {
            if (a[i-1] == b[j-1])
                dp[i][j] = dp[i-1][j-1];
            else {
                int mn = dp[i-1][j] < dp[i][j-1] ? dp[i-1][j] : dp[i][j-1];
                if (dp[i-1][j-1] < mn) mn = dp[i-1][j-1];
                dp[i][j] = 1 + mn;
            }
        }
    }
    return dp[m][n];
}

std::string Trie::spellCorrect(const std::string& word, int maxDist) const {
    std::vector<std::string> allWords;
    collectAllWords(root.get(), "", allWords);

    std::string bestWord;
    int bestDist = INT_MAX;

    for (size_t i = 0; i < allWords.size(); i++) {
        const std::string& w = allWords[i];
        int lenDiff = (int)w.size() - (int)word.size();
        if (lenDiff < 0) lenDiff = -lenDiff;
        if (lenDiff > maxDist) continue;

        int d = editDistance(word, w);
        if (d < bestDist) {
            bestDist = d;
            bestWord = w;
        }
        if (bestDist == 0) break;
    }

    if (bestDist <= maxDist) return bestWord;
    return "";
}

void Trie::collectAllWords(const TrieNode* node, const std::string& prefix,
                            std::vector<std::string>& results) const {
    if (node->isEnd) results.push_back(prefix);
    for (std::unordered_map<char, std::unique_ptr<TrieNode>>::const_iterator it
             = node->children.begin(); it != node->children.end(); ++it) {
        collectAllWords(it->second.get(), prefix + it->first, results);
    }
}

std::vector<std::string> Trie::getAllWords() const {
    std::vector<std::string> words;
    collectAllWords(root.get(), "", words);
    return words;
}
