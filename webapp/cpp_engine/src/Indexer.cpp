#include "Indexer.h"
#include "TextUtils.h"
#include <iostream>
#include <vector>

// Helper to get just filename from path
static std::string baseName(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) return path;
    return path.substr(pos + 1);
}

bool Indexer::addDocument(const std::string& filename) {
    if (!TextUtils::fileExists(filename)) {
        std::cerr << "  [ERROR] File not found: " << filename << "\n";
        return false;
    }
    std::string content = TextUtils::readFile(filename);
    if (content.empty()) {
        std::cerr << "  [WARN] Empty file: " << filename << "\n";
        return false;
    }

    int docId = nextDocId++;
    index.addDocument(docId, filename, content);

    std::vector<std::string> tokens = TextUtils::tokenize(content);
    for (size_t i = 0; i < tokens.size(); i++) {
        wordTrie.insert(tokens[i]);
    }
    return true;
}

void Indexer::indexFile(const std::string& filename, int threadId) {
    std::string content = TextUtils::readFile(filename);
    if (content.empty()) return;

    int docId = nextDocId++;
    index.addDocument(docId, filename, content);

    std::vector<std::string> tokens = TextUtils::tokenize(content);
    for (size_t i = 0; i < tokens.size(); i++) {
        wordTrie.insert(tokens[i]);
    }
    std::cout << "  Thread-" << threadId << " indexed: " << baseName(filename) << "\n";
}

void Indexer::addFolder(const std::string& folderPath, int numThreads) {
    std::vector<std::string> files = TextUtils::listFiles(folderPath, ".txt");
    std::vector<std::string> mdFiles = TextUtils::listFiles(folderPath, ".md");
    files.insert(files.end(), mdFiles.begin(), mdFiles.end());

    if (files.empty()) {
        std::cout << "  No .txt or .md files found in: " << folderPath << "\n";
        return;
    }

    std::cout << "  Found " << files.size() << " files. Indexing...\n\n";

    // Single-threaded for compatibility (no mutex/thread needed for MinGW issues)
    for (size_t i = 0; i < files.size(); i++) {
        int tid = (int)(i % numThreads) + 1;
        indexFile(files[i], tid);
    }

    std::cout << "\n  Done! " << nextDocId << " documents indexed.\n";
}
