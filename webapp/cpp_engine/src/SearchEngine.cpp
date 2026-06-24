#include "SearchEngine.h"
#include "TextUtils.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <iomanip>

// Helper: get filename from path
static std::string baseName(const std::string& path) {
    size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) return path;
    return path.substr(pos + 1);
}

// Helper: escape a string for safe embedding in JSON
static std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if ((unsigned char)c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

SearchEngine::SearchEngine()
    : indexer(index, wordTrie, analytics),
      ranker(index),
      boolSearch(index)
{}

bool SearchEngine::addDocument(const std::string& filename) {
    bool ok = indexer.addDocument(filename);
    if (ok) {
        analytics.recordIndexing(1, (int)index.getAllTerms().size());
        std::cout << "  Document added: " << baseName(filename)
                  << " (doc_id=" << indexer.getDocCount()-1 << ")\n";
    }
    return ok;
}

void SearchEngine::addFolder(const std::string& path, int threads) {
    indexer.addFolder(path, threads);
    analytics.recordIndexing(indexer.getDocCount(), (int)index.getAllTerms().size());
}

std::vector<std::string> SearchEngine::parseQueryTerms(const std::string& query) {
    std::vector<std::string> raw = TextUtils::tokenize(query);
    std::vector<std::string> terms;
    for (size_t i = 0; i < raw.size(); i++) {
        std::string lower = TextUtils::toLower(raw[i]);
        if (!TextUtils::isStopWord(lower)) terms.push_back(lower);
    }
    return terms;
}

bool SearchEngine::isBooleanQuery(const std::string& query) const {
    return (query.find(" AND ") != std::string::npos ||
            query.find(" OR ")  != std::string::npos ||
            query.find(" NOT ") != std::string::npos);
}

void SearchEngine::search(const std::string& query) {
    auto startTime = std::chrono::high_resolution_clock::now();

    if (index.numDocs() == 0) {
        std::cout << "  [!] No documents indexed. Use ADD_DOCUMENT first.\n";
        return;
    }

    std::vector<std::string> terms = parseQueryTerms(query);
    if (terms.empty()) {
        std::cout << "  [!] No valid search terms found.\n";
        return;
    }

    std::vector<SearchResult> results = ranker.rank(terms, 10);

    auto endTime = std::chrono::high_resolution_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    analytics.recordQuery(query, elapsedMs);

    for (size_t i = 0; i < terms.size(); i++) wordTrie.insert(terms[i], 1);

    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    if (results.empty()) {
        std::cout << "  No results found for: \"" << query << "\"\n";
        for (size_t i = 0; i < terms.size(); i++) {
            if (!index.hasTerm(terms[i])) {
                std::string suggestion = wordTrie.spellCorrect(terms[i]);
                if (!suggestion.empty() && suggestion != terms[i]) {
                    std::cout << "  Did you mean: \"" << suggestion << "\" ?\n";
                }
            }
        }
    } else {
        std::cout << "  SEARCH RESULTS for: \"" << query << "\"\n";
        std::cout << "  Found " << results.size() << " result(s) in "
                  << std::fixed << std::setprecision(3) << elapsedMs << " ms\n";
        std::cout << line << "\n";
        int rank = 1;
        for (size_t i = 0; i < results.size(); i++) {
            std::cout << "  " << rank++ << ". "
                      << baseName(results[i].filename)
                      << "  [Score: " << std::fixed << std::setprecision(4)
                      << results[i].score << "]\n";
            std::cout << "     " << results[i].snippet << "\n\n";
        }
    }
    std::cout << line << "\n";
}

void SearchEngine::booleanSearch(const std::string& query) {
    auto startTime = std::chrono::high_resolution_clock::now();

    if (index.numDocs() == 0) {
        std::cout << "  [!] No documents indexed.\n";
        return;
    }

    std::vector<int> docIds = boolSearch.execute(query);

    auto endTime = std::chrono::high_resolution_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    analytics.recordQuery(query, elapsedMs);

    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "  BOOLEAN SEARCH: \"" << query << "\"\n";
    std::cout << line << "\n";

    if (docIds.empty()) {
        std::cout << "  No documents match.\n";
    } else {
        std::cout << "  " << docIds.size() << " document(s) matched:\n\n";
        for (size_t i = 0; i < docIds.size(); i++) {
            const Document& doc = index.getDocument(docIds[i]);
            std::cout << "  " << (i+1) << ". " << baseName(doc.filename) << "\n";
        }
    }
    std::cout << line << "\n";
}

void SearchEngine::autocomplete(const std::string& prefix) {
    std::vector<std::pair<std::string,int>> suggestions
        = wordTrie.autocomplete(TextUtils::toLower(prefix), 8);

    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "  AUTOCOMPLETE for: \"" << prefix << "\"\n";
    std::cout << line << "\n";

    if (suggestions.empty()) {
        std::cout << "  No suggestions found.\n";
    } else {
        for (size_t i = 0; i < suggestions.size(); i++) {
            std::cout << "  " << (i+1) << ". " << suggestions[i].first;
            if (suggestions[i].second > 1)
                std::cout << "  (searched " << suggestions[i].second << " times)";
            std::cout << "\n";
        }
    }
    std::cout << line << "\n";
}

void SearchEngine::spellCheck(const std::string& word) {
    std::string lower = TextUtils::toLower(word);
    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "  SPELL CHECK: \"" << word << "\"\n";
    std::cout << line << "\n";

    if (wordTrie.search(lower)) {
        std::cout << "  \"" << word << "\" is spelled correctly.\n";
    } else {
        std::string suggestion = wordTrie.spellCorrect(lower, 3);
        if (!suggestion.empty()) {
            std::cout << "  Did you mean: \"" << suggestion << "\" ?\n";
            std::cout << "  Showing results for \"" << suggestion << "\"...\n";
            std::cout << line << "\n";
            search(suggestion);
            return;
        } else {
            std::cout << "  No suggestions found.\n";
        }
    }
    std::cout << line << "\n";
}

void SearchEngine::showStats() {
    analytics.recordIndexing(indexer.getDocCount(), (int)index.getAllTerms().size());
    analytics.printStats();
}

void SearchEngine::showTopSearches(int k) {
    std::vector<std::pair<std::string,int>> top = analytics.topSearches(k);
    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "  TOP " << k << " SEARCHED QUERIES\n";
    std::cout << line << "\n";
    if (top.empty()) {
        std::cout << "  No queries recorded yet.\n";
    } else {
        for (size_t i = 0; i < top.size(); i++) {
            std::cout << "  " << (i+1) << ". " << top[i].first
                      << "  (" << top[i].second << " times)\n";
        }
    }
    std::cout << line << "\n";
}

static void showIndex(const InvertedIndex& index) {
    std::vector<std::string> terms = index.getAllTerms();
    std::sort(terms.begin(), terms.end());

    const std::string line(50, '-');
    std::cout << "\n" << line << "\n";
    std::cout << "  INVERTED INDEX (" << terms.size() << " terms)\n";
    std::cout << line << "\n";

    int shown = 0;
    for (size_t ti = 0; ti < terms.size(); ti++) {
        const std::string& term = terms[ti];
        if (term.size() <= 1) continue;
        const std::vector<PostingEntry>& postings = index.getPostings(term);
        std::cout << "  " << std::left << std::setw(20) << term << " -> [";
        for (size_t i = 0; i < postings.size(); i++) {
            std::cout << "doc" << postings[i].docId
                      << "(tf=" << postings[i].termFrequency << ")";
            if (i+1 < postings.size()) std::cout << ", ";
        }
        std::cout << "]\n";
        if (++shown >= 30) {
            std::cout << "  ... (showing first 30 terms)\n";
            break;
        }
    }
    std::cout << line << "\n";
}

void SearchEngine::printBanner() {
    std::cout << "\n";
    std::cout << "  ___  _   _  __  __  _  ___ ___  ___  _  _  ___\n";
    std::cout << " / __|| \\_/ ||  \\/  || |/ __|| __||  _|| \\| |/ __|\n";
    std::cout << " \\__ \\| |-| || |\\/| || |\\__ \\| _| | |  | .  |\\__ \\\n";
    std::cout << " |___/|_| |_||_|  |_||_||___/|___||___||_|\\_||___/\n";
    std::cout << "\n";
    std::cout << "         Mini Search Engine v1.0\n";
    std::cout << "   Built with: Trie | Inverted Index | TF-IDF\n";
    std::cout << "        Heaps | DP | Windows Compatible\n";
}

void SearchEngine::printHelp() {
    std::cout << "\n";
    std::cout << "  ============================================\n";
    std::cout << "   COMMANDS\n";
    std::cout << "  ============================================\n";
    std::cout << "   ADD_DOCUMENT <file>      Add & index a file\n";
    std::cout << "   ADD_FOLDER <dir>         Index all .txt files\n";
    std::cout << "\n";
    std::cout << "   SEARCH <query>           Ranked TF-IDF search\n";
    std::cout << "   SEARCH <t1> AND <t2>     Boolean AND search\n";
    std::cout << "   SEARCH <t1> OR  <t2>     Boolean OR search\n";
    std::cout << "   SEARCH <t1> NOT <t2>     Boolean NOT search\n";
    std::cout << "\n";
    std::cout << "   AUTOCOMPLETE <prefix>    Show suggestions\n";
    std::cout << "   SPELLCHECK <word>        Check & correct spelling\n";
    std::cout << "   TOP_SEARCHES             Most searched queries\n";
    std::cout << "   STATS                    Index statistics\n";
    std::cout << "   SHOW_INDEX               Display inverted index\n";
    std::cout << "   HELP                     Show this help\n";
    std::cout << "   EXIT / QUIT              Exit\n";
    std::cout << "  ============================================\n";
}

void SearchEngine::handleCommand(const std::string& line) {
    if (line.empty()) return;

    std::string upper = line;
    for (size_t i = 0; i < upper.size(); i++)
        upper[i] = (char)std::toupper((unsigned char)upper[i]);

    if (upper.substr(0, 13) == "ADD_DOCUMENT ") {
        addDocument(TextUtils::trim(line.substr(13)));
        return;
    }
    if (upper.substr(0, 11) == "ADD_FOLDER ") {
        addFolder(TextUtils::trim(line.substr(11)), 4);
        return;
    }
    if (upper.substr(0, 13) == "AUTOCOMPLETE ") {
        autocomplete(TextUtils::trim(line.substr(13)));
        return;
    }
    if (upper.substr(0, 11) == "SPELLCHECK ") {
        spellCheck(TextUtils::trim(line.substr(11)));
        return;
    }
    if (upper == "TOP_SEARCHES" || upper.substr(0,12) == "TOP_SEARCHES") {
        int k = 10;
        if (line.size() > 12) {
            try { k = std::stoi(TextUtils::trim(line.substr(12))); } catch(...) {}
        }
        showTopSearches(k);
        return;
    }
    if (upper == "STATS")      { showStats(); return; }
    if (upper == "SHOW_INDEX") { showIndex(index); return; }
    if (upper == "HELP")       { printHelp(); return; }
    if (upper == "EXIT" || upper == "QUIT") {
        std::cout << "\n  Goodbye!\n\n";
        exit(0);
    }
    if (upper.size() >= 7 && upper.substr(0, 7) == "SEARCH ") {
        std::string query = TextUtils::trim(line.substr(7));
        if (query.empty()) { std::cout << "  [!] Please provide a search query.\n"; return; }
        if (isBooleanQuery(query)) booleanSearch(query);
        else                       search(query);
        return;
    }
    std::cout << "  [!] Unknown command. Type HELP for commands.\n";
}

// =============================================
//  JSON API MODE
//  Reuses the exact same ranker / trie / boolSearch / analytics logic
//  as the interactive commands above. Only the output format differs.
// =============================================

std::string SearchEngine::searchJson(const std::string& query, int k) {
    std::ostringstream out;

    if (index.numDocs() == 0) {
        out << "{\"query\":\"" << jsonEscape(query)
            << "\",\"error\":\"No documents indexed\",\"results\":[]}";
        return out.str();
    }

    std::vector<std::string> terms = parseQueryTerms(query);
    if (terms.empty()) {
        out << "{\"query\":\"" << jsonEscape(query)
            << "\",\"error\":\"No valid search terms\",\"results\":[]}";
        return out.str();
    }

    auto startTime = std::chrono::high_resolution_clock::now();

    std::vector<int> boolDocIds;
    std::vector<SearchResult> results;
    bool boolean = isBooleanQuery(query);
    if (boolean) {
        boolDocIds = boolSearch.execute(query);
    } else {
        results = ranker.rank(terms, k);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    analytics.recordQuery(query, elapsedMs);
    for (size_t i = 0; i < terms.size(); i++) wordTrie.insert(terms[i], 1);

    out << "{";
    out << "\"query\":\"" << jsonEscape(query) << "\",";
    out << "\"boolean\":" << (boolean ? "true" : "false") << ",";
    out << "\"elapsed_ms\":" << std::fixed << std::setprecision(3) << elapsedMs << ",";

    if (boolean) {
        out << "\"results\":[";
        for (size_t i = 0; i < boolDocIds.size(); i++) {
            const Document& doc = index.getDocument(boolDocIds[i]);
            out << "{\"filename\":\"" << jsonEscape(baseName(doc.filename)) << "\"}";
            if (i + 1 < boolDocIds.size()) out << ",";
        }
        out << "]";
    } else {
        out << "\"results\":[";
        for (size_t i = 0; i < results.size(); i++) {
            out << "{";
            out << "\"filename\":\"" << jsonEscape(baseName(results[i].filename)) << "\",";
            out << "\"score\":" << std::fixed << std::setprecision(4) << results[i].score << ",";
            out << "\"snippet\":\"" << jsonEscape(results[i].snippet) << "\"";
            out << "}";
            if (i + 1 < results.size()) out << ",";
        }
        out << "],";

        // Spell suggestions when nothing matched (same logic as console search())
        out << "\"suggestions\":[";
        bool first = true;
        if (results.empty()) {
            for (size_t i = 0; i < terms.size(); i++) {
                if (!index.hasTerm(terms[i])) {
                    std::string suggestion = wordTrie.spellCorrect(terms[i]);
                    if (!suggestion.empty() && suggestion != terms[i]) {
                        if (!first) out << ",";
                        out << "\"" << jsonEscape(suggestion) << "\"";
                        first = false;
                    }
                }
            }
        }
        out << "]";
    }
    out << "}";
    return out.str();
}

std::string SearchEngine::autocompleteJson(const std::string& prefix, int k) {
    std::vector<std::pair<std::string,int>> suggestions
        = wordTrie.autocomplete(TextUtils::toLower(prefix), k);

    std::ostringstream out;
    out << "{\"prefix\":\"" << jsonEscape(prefix) << "\",\"suggestions\":[";
    for (size_t i = 0; i < suggestions.size(); i++) {
        out << "{\"word\":\"" << jsonEscape(suggestions[i].first)
            << "\",\"frequency\":" << suggestions[i].second << "}";
        if (i + 1 < suggestions.size()) out << ",";
    }
    out << "]}";
    return out.str();
}

std::string SearchEngine::spellCheckJson(const std::string& word) {
    std::string lower = TextUtils::toLower(word);
    std::ostringstream out;
    out << "{\"word\":\"" << jsonEscape(word) << "\",";
    if (wordTrie.search(lower)) {
        out << "\"correct\":true,\"suggestion\":null}";
    } else {
        std::string suggestion = wordTrie.spellCorrect(lower, 3);
        out << "\"correct\":false,";
        if (!suggestion.empty()) {
            out << "\"suggestion\":\"" << jsonEscape(suggestion) << "\"";
        } else {
            out << "\"suggestion\":null";
        }
        out << "}";
    }
    return out.str();
}

std::string SearchEngine::statsJson() {
    analytics.recordIndexing(indexer.getDocCount(), (int)index.getAllTerms().size());
    std::vector<std::pair<std::string,int>> top = analytics.topSearches(5);

    std::ostringstream out;
    out << "{";
    out << "\"doc_count\":" << index.numDocs() << ",";
    out << "\"term_count\":" << index.getAllTerms().size() << ",";
    out << "\"top_searches\":[";
    for (size_t i = 0; i < top.size(); i++) {
        out << "{\"query\":\"" << jsonEscape(top[i].first)
            << "\",\"count\":" << top[i].second << "}";
        if (i + 1 < top.size()) out << ",";
    }
    out << "]";
    out << "}";
    return out.str();
}

void SearchEngine::run() {
    printBanner();
    printHelp();
    std::string line;
    while (true) {
        std::cout << "\n  > ";
        if (!std::getline(std::cin, line)) break;
        line = TextUtils::trim(line);
        handleCommand(line);
    }
}
