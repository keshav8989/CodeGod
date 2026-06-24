#include "Analytics.h"
#include <algorithm>
#include <queue>
#include <iomanip>
#include <iostream>
#include <numeric>

void Analytics::recordQuery(const std::string& query, double timeMs) {
    queryCount[query]++;
    queriesProcessed++;
    totalTimeMs += timeMs;
    queryTimes.push_back(timeMs);
}

void Analytics::recordIndexing(int docsAdded, int uniqueWords) {
    docsIndexed += docsAdded;
    totalUniqueWords = uniqueWords;
}

double Analytics::avgSearchTimeMs() const {
    if (queryTimes.empty()) return 0.0;
    return totalTimeMs / (double)queryTimes.size();
}

std::vector<std::pair<std::string, int>> Analytics::topSearches(int k) const {
    using QItem = std::pair<int, std::string>;
    std::priority_queue<QItem, std::vector<QItem>, std::greater<QItem>> minHeap;

    for (std::unordered_map<std::string,int>::const_iterator it = queryCount.begin();
         it != queryCount.end(); ++it) {
        minHeap.push(std::make_pair(it->second, it->first));
        if ((int)minHeap.size() > k) minHeap.pop();
    }

    std::vector<std::pair<std::string, int>> result;
    while (!minHeap.empty()) {
        result.push_back(std::make_pair(minHeap.top().second, minHeap.top().first));
        minHeap.pop();
    }
    std::sort(result.begin(), result.end(),
        [](const std::pair<std::string,int>& a, const std::pair<std::string,int>& b){
            return a.second > b.second;
        });
    return result;
}

void Analytics::printStats() const {
    const std::string line = std::string(40, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "       SEARCH ENGINE STATS\n";
    std::cout << line << "\n";
    std::cout << std::left << std::setw(28) << "  Documents Indexed"
              << ": " << docsIndexed << "\n";
    std::cout << std::left << std::setw(28) << "  Unique Words"
              << ": " << totalUniqueWords << "\n";
    std::cout << std::left << std::setw(28) << "  Queries Processed"
              << ": " << queriesProcessed << "\n";
    std::cout << std::left << std::setw(28) << "  Avg Search Time"
              << ": " << std::fixed << std::setprecision(4)
              << avgSearchTimeMs() << " ms\n";
    std::cout << line << "\n";
}
