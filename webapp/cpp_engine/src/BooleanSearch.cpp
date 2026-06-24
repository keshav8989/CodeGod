#include "BooleanSearch.h"
#include "TextUtils.h"
#include <sstream>
#include <algorithm>
#include <iostream>

// =============================================
//  GET DOC SET FOR A TERM
// =============================================
std::set<int> BooleanSearch::getDocSet(const std::string& term) const {
    std::set<int> docSet;
    std::string lower = TextUtils::toLower(term);
    const auto& postings = index.getPostings(lower);
    for (const auto& entry : postings) docSet.insert(entry.docId);
    return docSet;
}

std::set<int> BooleanSearch::intersect(const std::set<int>& a, const std::set<int>& b) const {
    std::set<int> result;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(),
                          std::inserter(result, result.begin()));
    return result;
}

std::set<int> BooleanSearch::unionSets(const std::set<int>& a, const std::set<int>& b) const {
    std::set<int> result;
    std::set_union(a.begin(), a.end(), b.begin(), b.end(),
                   std::inserter(result, result.begin()));
    return result;
}

std::set<int> BooleanSearch::difference(const std::set<int>& a, const std::set<int>& b) const {
    std::set<int> result;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(),
                        std::inserter(result, result.begin()));
    return result;
}

// =============================================
//  PARSE AND EXECUTE BOOLEAN QUERY
//  Supports: term AND term, term OR term, term NOT term
//  Simple left-to-right evaluation (one operator)
// =============================================
std::vector<int> BooleanSearch::execute(const std::string& query) const {
    // Tokenize by spaces; detect AND/OR/NOT operators
    std::vector<std::string> tokens = TextUtils::split(query, ' ');

    if (tokens.empty()) return {};

    // Trim each token
    for (auto& t : tokens) t = TextUtils::trim(t);

    // Single term search
    if (tokens.size() == 1) {
        auto s = getDocSet(TextUtils::toLower(tokens[0]));
        return std::vector<int>(s.begin(), s.end());
    }

    // Multi-operator left-to-right evaluation
    // e.g. "graph AND dp OR trie NOT bfs"
    std::set<int> result;
    std::string op = "OR"; // default: union everything
    bool firstTerm = true;

    for (size_t i = 0; i < tokens.size(); i++) {
        std::string upper = tokens[i];
        std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

        if (upper == "AND" || upper == "OR" || upper == "NOT") {
            op = upper;
            continue;
        }

        // It's a search term
        std::set<int> termSet = getDocSet(TextUtils::toLower(tokens[i]));

        if (firstTerm) {
            result = termSet;
            firstTerm = false;
        } else if (op == "AND") {
            result = intersect(result, termSet);
        } else if (op == "OR") {
            result = unionSets(result, termSet);
        } else if (op == "NOT") {
            result = difference(result, termSet);
        }
    }

    return std::vector<int>(result.begin(), result.end());
}
