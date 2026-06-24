#include "TextUtils.h"
#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>
#include <sstream>
#include <set>
#include <iostream>
#include <sys/stat.h>

#ifdef _WIN32
  #include <windows.h>
  #include <io.h>
  #include <direct.h>
#else
  #include <dirent.h>
#endif

namespace TextUtils {

static const std::set<std::string> STOP_WORDS = {
    "a","an","the","and","or","but","in","on","at","to","for","of","with",
    "by","from","is","was","are","were","be","been","being","have","has",
    "had","do","does","did","will","would","could","should","may","might",
    "shall","can","need","dare","ought","used","it","its","this","that",
    "these","those","i","me","my","we","our","you","your","he","him","his",
    "she","her","they","them","their","what","which","who","whom","not","no",
    "nor","so","yet","both","either","neither","each","few","more","most",
    "other","some","such","than","too","very","just","as","if","then","than",
    "also","about","into","through","during","before","after","above","below",
    "between","out","up","down","off","over","under","again","further","s",
    "t","don","doesn","didn","won","can","re","ve","ll","m","o","d"
};

std::string toLower(const std::string& s) {
    std::string result = s;
    for (size_t i = 0; i < result.size(); i++)
        result[i] = (char)std::tolower((unsigned char)result[i]);
    return result;
}

std::string cleanWord(const std::string& w) {
    std::string result;
    for (size_t i = 0; i < w.size(); i++) {
        char c = w[i];
        if (std::isalpha((unsigned char)c) || c == '\'')
            result += (char)std::tolower((unsigned char)c);
    }
    while (!result.empty() && result.front() == '\'') result.erase(0,1);
    while (!result.empty() && result.back()  == '\'') result.erase(result.size()-1,1);
    return result;
}

std::vector<std::string> tokenize(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (std::isalpha((unsigned char)c) || c == '\'') {
            current += (char)std::tolower((unsigned char)c);
        } else {
            if (!current.empty()) {
                while (!current.empty() && current.front() == '\'') current.erase(0,1);
                while (!current.empty() && current.back()  == '\'') current.erase(current.size()-1,1);
                if (!current.empty()) tokens.push_back(current);
                current.clear();
            }
        }
    }
    if (!current.empty()) {
        while (!current.empty() && current.front() == '\'') current.erase(0,1);
        while (!current.empty() && current.back()  == '\'') current.erase(current.size()-1,1);
        if (!current.empty()) tokens.push_back(current);
    }
    return tokens;
}

std::string stem(const std::string& word) {
    std::string w = word;
    int len = (int)w.size();
    if (len <= 3) return w;

    // Helper lambda replaced with inline checks
    #define ENDS(suf) (len >= (int)strlen(suf) && w.compare(len-(int)strlen(suf),(int)strlen(suf),suf)==0)
    #define STRIP(suf) do { w = w.substr(0, len-(int)strlen(suf)); len=(int)w.size(); } while(0)

    if (ENDS("ing") && len>5) { STRIP("ing"); return w; }
    if (ENDS("tions") && len>6) { STRIP("tions"); return w; }
    if (ENDS("tion") && len>5) { STRIP("tion"); return w; }
    if (ENDS("ness") && len>5) { STRIP("ness"); return w; }
    if (ENDS("ments") && len>6) { STRIP("ments"); return w; }
    if (ENDS("ment") && len>5) { STRIP("ment"); return w; }
    if (ENDS("ized") && len>5) { STRIP("ized"); return w; }
    if (ENDS("ise") && len>4) { STRIP("ise"); return w; }
    if (ENDS("ize") && len>4) { STRIP("ize"); return w; }
    if (ENDS("ous") && len>4) { STRIP("ous"); return w; }
    if (ENDS("ive") && len>4) { STRIP("ive"); return w; }
    if (ENDS("ful") && len>4) { STRIP("ful"); return w; }
    if (ENDS("less") && len>5) { STRIP("less"); return w; }
    if (ENDS("ally") && len>5) { STRIP("ally"); return w; }
    if (ENDS("ly") && len>4) { STRIP("ly"); return w; }
    if (ENDS("ers") && len>5) { STRIP("ers"); return w; }
    if (ENDS("er") && len>4) { STRIP("er"); return w; }
    if (ENDS("ed") && len>4) { STRIP("ed"); return w; }
    if (ENDS("s") && len>4 && w[len-2]!='s') { STRIP("s"); return w; }

    #undef ENDS
    #undef STRIP
    return w;
}

bool isStopWord(const std::string& word) {
    return STOP_WORDS.count(word) > 0;
}

std::vector<std::string> removeStopWords(const std::vector<std::string>& tokens) {
    std::vector<std::string> result;
    result.reserve(tokens.size());
    for (size_t i = 0; i < tokens.size(); i++) {
        if (!isStopWord(tokens[i])) result.push_back(tokens[i]);
    }
    return result;
}

std::string readFile(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) return "";
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

bool fileExists(const std::string& filename) {
    struct stat buf;
    return (stat(filename.c_str(), &buf) == 0);
}

// Cross-platform directory listing
std::vector<std::string> listFiles(const std::string& dirPath, const std::string& ext) {
    std::vector<std::string> files;
#ifdef _WIN32
    std::string pattern = dirPath + "\\*";
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pattern.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return files;
    do {
        std::string name(fd.cFileName);
        if (name == "." || name == "..") continue;
        std::string fullPath = dirPath + "\\" + name;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            // recurse
            std::vector<std::string> sub = listFiles(fullPath, ext);
            files.insert(files.end(), sub.begin(), sub.end());
        } else {
            if (ext.empty()) {
                files.push_back(fullPath);
            } else {
                if (name.size() >= ext.size() &&
                    name.compare(name.size()-ext.size(), ext.size(), ext) == 0)
                    files.push_back(fullPath);
            }
        }
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
#else
    DIR* dp = opendir(dirPath.c_str());
    if (!dp) return files;
    struct dirent* entry;
    while ((entry = readdir(dp)) != NULL) {
        std::string name(entry->d_name);
        if (name == "." || name == "..") continue;
        std::string fullPath = dirPath + "/" + name;
        struct stat st;
        if (stat(fullPath.c_str(), &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            std::vector<std::string> sub = listFiles(fullPath, ext);
            files.insert(files.end(), sub.begin(), sub.end());
        } else {
            if (ext.empty()) {
                files.push_back(fullPath);
            } else {
                if (name.size() >= ext.size() &&
                    name.compare(name.size()-ext.size(), ext.size(), ext) == 0)
                    files.push_back(fullPath);
            }
        }
    }
    closedir(dp);
#endif
    return files;
}

std::string highlightTerms(const std::string& text, const std::vector<std::string>& terms) {
    std::istringstream iss(text);
    std::string word, result;
    while (iss >> word) {
        std::string lower = toLower(cleanWord(word));
        bool matched = false;
        for (size_t i = 0; i < terms.size(); i++) {
            if (lower == terms[i] || stem(lower) == stem(terms[i])) { matched = true; break; }
        }
        if (matched) result += "[[" + word + "]]";
        else         result += word;
        result += " ";
    }
    return result;
}

std::vector<std::string> split(const std::string& s, char delim) {
    std::vector<std::string> tokens;
    std::istringstream iss(s);
    std::string tok;
    while (std::getline(iss, tok, delim)) {
        if (!tok.empty()) tokens.push_back(tok);
    }
    return tokens;
}

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

} // namespace TextUtils
