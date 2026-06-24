#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <set>
#include <map>

// =============================================
//  POSTING LIST ENTRY
// =============================================
struct PostingEntry {
    int docId;
    int termFrequency;      // how many times term appears in doc
    std::vector<int> positions;  // positions for snippet extraction

    PostingEntry(int id, int tf, std::vector<int> pos)
        : docId(id), termFrequency(tf), positions(std::move(pos)) {}
};

// =============================================
//  DOCUMENT METADATA
// =============================================
struct Document {
    int id;
    std::string filename;
    std::string content;
    std::vector<std::string> tokens;
    int wordCount = 0;
};

// =============================================
//  INVERTED INDEX
// =============================================
class InvertedIndex {
public:
    // Add a document to the index
    void addDocument(int docId, const std::string& filename, const std::string& content);

    // Get posting list for a term
    const std::vector<PostingEntry>& getPostings(const std::string& term) const;

    // Get all indexed terms
    std::vector<std::string> getAllTerms() const;

    // Get document by ID
    const Document& getDocument(int docId) const;

    // Total number of documents
    int numDocs() const { return (int)documents.size(); }

    // Document frequency (how many docs contain the term)
    int docFrequency(const std::string& term) const;

    // All document IDs
    std::vector<int> getAllDocIds() const;

    // Check if term exists
    bool hasTerm(const std::string& term) const;

private:
    // term -> list of PostingEntry
    std::unordered_map<std::string, std::vector<PostingEntry>> index;

    // docId -> Document
    std::unordered_map<int, Document> documents;

    static const std::vector<PostingEntry> EMPTY_POSTINGS;
};
