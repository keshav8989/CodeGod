#pragma once
#include "InvertedIndex.h"
#include <string>
#include <vector>
#include <set>

// =============================================
//  BOOLEAN SEARCH  (AND / OR / NOT)
// =============================================
class BooleanSearch {
public:
    explicit BooleanSearch(const InvertedIndex& idx) : index(idx) {}

    // Parse and execute a boolean query like "graph AND dp", "graph OR trie", "graph NOT dp"
    // Returns set of docIds
    std::vector<int> execute(const std::string& query) const;

private:
    const InvertedIndex& index;

    std::set<int> getDocSet(const std::string& term) const;
    std::set<int> intersect(const std::set<int>& a, const std::set<int>& b) const;
    std::set<int> unionSets(const std::set<int>& a, const std::set<int>& b) const;
    std::set<int> difference(const std::set<int>& a, const std::set<int>& b) const;
};
