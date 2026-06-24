#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
#include <chrono>

// =============================================
//  ANALYTICS  (Query stats, Top searches, timing)
// =============================================
class Analytics {
public:
    void recordQuery(const std::string& query, double timeMs);
    void recordIndexing(int docsAdded, int uniqueWords);

    // Top K most searched queries using a min-heap
    std::vector<std::pair<std::string, int>> topSearches(int k = 10) const;

    void printStats() const;

    int totalQueries() const { return queriesProcessed; }
    double avgSearchTimeMs() const;

private:
    std::unordered_map<std::string, int> queryCount;
    int queriesProcessed = 0;
    int docsIndexed = 0;
    int totalUniqueWords = 0;
    double totalTimeMs = 0.0;
    std::vector<double> queryTimes;
};
