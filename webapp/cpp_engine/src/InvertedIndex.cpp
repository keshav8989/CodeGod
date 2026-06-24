#include "InvertedIndex.h"
#include "TextUtils.h"
#include <algorithm>

const std::vector<PostingEntry> InvertedIndex::EMPTY_POSTINGS;

void InvertedIndex::addDocument(int docId, const std::string& filename, const std::string& content) {
    Document doc;
    doc.id       = docId;
    doc.filename = filename;
    doc.content  = content;

    std::vector<std::string> raw = TextUtils::tokenize(content);
    std::vector<std::string> filtered = TextUtils::removeStopWords(raw);

    doc.tokens    = filtered;
    doc.wordCount = (int)filtered.size();
    documents[docId] = doc;

    std::unordered_map<std::string, std::pair<int, std::vector<int>>> termInfo;
    for (int pos = 0; pos < (int)filtered.size(); pos++) {
        const std::string& tok = filtered[pos];
        std::string stemmed = TextUtils::stem(tok);
        termInfo[tok].first++;
        termInfo[tok].second.push_back(pos);
        if (stemmed != tok) {
            termInfo[stemmed].first++;
            termInfo[stemmed].second.push_back(pos);
        }
    }

    for (std::unordered_map<std::string, std::pair<int,std::vector<int>>>::iterator
             it = termInfo.begin(); it != termInfo.end(); ++it) {
        index[it->first].push_back(PostingEntry(docId, it->second.first, it->second.second));
    }
}

const std::vector<PostingEntry>& InvertedIndex::getPostings(const std::string& term) const {
    std::unordered_map<std::string, std::vector<PostingEntry>>::const_iterator it
        = index.find(term);
    if (it == index.end()) {
        std::string stemmed = TextUtils::stem(term);
        std::unordered_map<std::string, std::vector<PostingEntry>>::const_iterator it2
            = index.find(stemmed);
        if (it2 == index.end()) return EMPTY_POSTINGS;
        return it2->second;
    }
    return it->second;
}

std::vector<std::string> InvertedIndex::getAllTerms() const {
    std::vector<std::string> terms;
    terms.reserve(index.size());
    for (std::unordered_map<std::string, std::vector<PostingEntry>>::const_iterator it
             = index.begin(); it != index.end(); ++it) {
        terms.push_back(it->first);
    }
    return terms;
}

const Document& InvertedIndex::getDocument(int docId) const {
    return documents.at(docId);
}

int InvertedIndex::docFrequency(const std::string& term) const {
    const std::vector<PostingEntry>& postings = getPostings(term);
    return (int)postings.size();
}

std::vector<int> InvertedIndex::getAllDocIds() const {
    std::vector<int> ids;
    ids.reserve(documents.size());
    for (std::unordered_map<int, Document>::const_iterator it = documents.begin();
         it != documents.end(); ++it) {
        ids.push_back(it->first);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

bool InvertedIndex::hasTerm(const std::string& term) const {
    return index.count(term) > 0 || index.count(TextUtils::stem(term)) > 0;
}
