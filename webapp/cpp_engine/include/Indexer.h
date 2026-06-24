#pragma once
#include "InvertedIndex.h"
#include "Trie.h"
#include "Analytics.h"
#include <string>
#include <vector>

// =============================================
//  INDEXER  (Windows-compatible, no threads)
// =============================================
class Indexer {
public:
    Indexer(InvertedIndex& idx, Trie& trie, Analytics& analytics)
        : index(idx), wordTrie(trie), analytics(analytics), nextDocId(0) {}

    bool addDocument(const std::string& filename);
    void addFolder(const std::string& folderPath, int numThreads = 4);
    int getDocCount() const { return nextDocId; }

private:
    InvertedIndex& index;
    Trie& wordTrie;
    Analytics& analytics;
    int nextDocId;

    void indexFile(const std::string& filename, int threadId);
};
