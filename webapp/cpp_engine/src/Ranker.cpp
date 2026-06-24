#include "Ranker.h"
#include "TextUtils.h"
#include <cmath>
#include <queue>
#include <algorithm>
#include <sstream>
#include <unordered_map>

double Ranker::computeTF(int termFreq, int docLength) const {
    if (docLength == 0) return 0.0;
    return (double)termFreq / (double)docLength;
}

double Ranker::computeIDF(int docFreq, int totalDocs) const {
    if (docFreq == 0) return 0.0;
    return std::log((double)(totalDocs + 1) / (double)(docFreq + 1)) + 1.0;
}

std::vector<SearchResult> Ranker::rank(const std::vector<std::string>& queryTerms, int k) const {
    if (queryTerms.empty() || index.numDocs() == 0) return std::vector<SearchResult>();

    int N = index.numDocs();
    std::unordered_map<int, double> scores;

    for (size_t qi = 0; qi < queryTerms.size(); qi++) {
        const std::string& term = queryTerms[qi];
        const std::vector<PostingEntry>& postings = index.getPostings(term);
        int df = (int)postings.size();
        double idf = computeIDF(df, N);

        for (size_t pi = 0; pi < postings.size(); pi++) {
            const Document& doc = index.getDocument(postings[pi].docId);
            double tf = computeTF(postings[pi].termFrequency, doc.wordCount);
            scores[postings[pi].docId] += tf * idf;
        }
    }

    using ScorePair = std::pair<double, int>;
    std::priority_queue<ScorePair, std::vector<ScorePair>, std::greater<ScorePair>> heap;

    for (std::unordered_map<int,double>::iterator it = scores.begin();
         it != scores.end(); ++it) {
        heap.push(std::make_pair(it->second, it->first));
        if ((int)heap.size() > k) heap.pop();
    }

    std::vector<SearchResult> results;
    while (!heap.empty()) {
        double sc   = heap.top().first;
        int docId   = heap.top().second;
        heap.pop();
        const Document& doc = index.getDocument(docId);
        std::string snippet = extractSnippet(doc, queryTerms);
        results.push_back(SearchResult(docId, doc.filename, sc, snippet));
    }
    std::sort(results.begin(), results.end(), std::greater<SearchResult>());
    return results;
}

std::string Ranker::extractSnippet(const Document& doc,
                                    const std::vector<std::string>& queryTerms,
                                    int windowSize) const {
    const std::vector<std::string>& tokens = doc.tokens;
    if (tokens.empty()) return "";

    int bestPos = -1;
    for (int i = 0; i < (int)tokens.size(); i++) {
        std::string stemmed = TextUtils::stem(tokens[i]);
        for (size_t qi = 0; qi < queryTerms.size(); qi++) {
            if (tokens[i] == queryTerms[qi] || stemmed == TextUtils::stem(queryTerms[qi])) {
                bestPos = i;
                break;
            }
        }
        if (bestPos >= 0) break;
    }

    if (bestPos < 0) {
        int end = windowSize < (int)tokens.size() ? windowSize : (int)tokens.size();
        std::string result;
        for (int i = 0; i < end; i++) result += tokens[i] + " ";
        return "\"..." + TextUtils::trim(result) + "...\"";
    }

    int start = bestPos - windowSize/2;
    if (start < 0) start = 0;
    int end = start + windowSize;
    if (end > (int)tokens.size()) end = (int)tokens.size();
    start = end - windowSize;
    if (start < 0) start = 0;

    std::ostringstream oss;
    oss << "\"...";
    for (int i = start; i < end; i++) {
        std::string tok = tokens[i];
        bool isMatch = false;
        std::string stemmed = TextUtils::stem(tok);
        for (size_t qi = 0; qi < queryTerms.size(); qi++) {
            if (tok == queryTerms[qi] || stemmed == TextUtils::stem(queryTerms[qi])) {
                isMatch = true; break;
            }
        }
        if (isMatch) oss << "[[" << tok << "]]";
        else         oss << tok;
        if (i < end-1) oss << " ";
    }
    oss << "...\"";
    return oss.str();
}
