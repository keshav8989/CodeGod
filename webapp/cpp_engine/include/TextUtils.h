#pragma once
#include <string>
#include <vector>
#include <set>

// =============================================
//  TEXT UTILITIES
// =============================================
namespace TextUtils {

    // Lowercase a string
    std::string toLower(const std::string& s);

    // Tokenize text into words (splits on non-alpha chars)
    std::vector<std::string> tokenize(const std::string& text);

    // Simple Porter-style stemmer (light version)
    std::string stem(const std::string& word);

    // Remove stop words from token list
    std::vector<std::string> removeStopWords(const std::vector<std::string>& tokens);

    // Check if a word is a stop word
    bool isStopWord(const std::string& word);

    // Read entire file into string
    std::string readFile(const std::string& filename);

    // Check if file exists
    bool fileExists(const std::string& filename);

    // List files in a directory
    std::vector<std::string> listFiles(const std::string& dirPath, const std::string& ext = "");

    // Highlight terms in a snippet (wraps matched terms with [[ ]])
    std::string highlightTerms(const std::string& text, const std::vector<std::string>& terms);

    // Split string by delimiter
    std::vector<std::string> split(const std::string& s, char delim);

    // Trim whitespace
    std::string trim(const std::string& s);

    // Remove punctuation from word
    std::string cleanWord(const std::string& w);
}
