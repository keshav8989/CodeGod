#pragma once
#include "InvertedIndex.h"
#include <vector>
#include <string>
#include <utility>

// =============================================
//  SEARCH RESULT
// =============================================
struct SearchResult {
    int docId;
    std::string filename;
    double score;
    std::string snippet;

    SearchResult(int id, const std::string& fn, double sc, const std::string& snip)
        : docId(id), filename(fn), score(sc), snippet(snip) {}

    bool operator>(const SearchResult& other) const { return score > other.score; }
};

// =============================================
//  TF-IDF RANKER
// =============================================
class Ranker {
public:
    explicit Ranker(const InvertedIndex& idx) : index(idx) {}

    // Rank documents for a list of query terms, returns top-k
    std::vector<SearchResult> rank(const std::vector<std::string>& queryTerms, int k = 10) const;

    // Extract snippet for a document around the query terms
    std::string extractSnippet(const Document& doc,
                               const std::vector<std::string>& queryTerms,
                               int windowSize = 10) const;

private:
    const InvertedIndex& index;

    double computeTF(int termFreq, int docLength) const;
    double computeIDF(int docFreq, int totalDocs) const;
};
