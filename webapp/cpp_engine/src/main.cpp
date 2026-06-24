#include "SearchEngine.h"
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Original behaviour (unchanged): no flags -> interactive REPL.
//
// New behaviour (added for the web interface):
//   ./searchengine --folder data --json search "machine learning"
//   ./searchengine --folder data --json autocomplete "mach"
//   ./searchengine --folder data --json spellcheck "machne"
//   ./searchengine --folder data --json stats
//
// In --json mode the program indexes the given folder, performs exactly
// one action, prints a single line of JSON to stdout, and exits.
// All the indexing/ranking/trie/boolean-search logic is identical to the
// interactive mode above -- only the output format changes.

int main(int argc, char* argv[]) {
    SearchEngine engine;

    std::vector<std::string> args(argv + 1, argv + argc);

    std::string folder;
    bool jsonMode = false;
    std::vector<std::string> rest;

    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == "--folder" && i + 1 < args.size()) {
            folder = args[++i];
        } else if (args[i] == "--json") {
            jsonMode = true;
        } else {
            rest.push_back(args[i]);
        }
    }

    if (jsonMode) {
        if (!folder.empty()) {
            // addFolder() prints human-readable progress lines (by design,
            // for the interactive mode). In JSON mode we want stdout to
            // contain ONLY the final JSON line, so we temporarily redirect
            // cout to a throwaway buffer while indexing runs. No indexing
            // logic is touched -- this only silences its console output.
            std::ostringstream discard;
            std::streambuf* oldBuf = std::cout.rdbuf(discard.rdbuf());
            engine.addFolder(folder);
            std::cout.rdbuf(oldBuf);
        }

        if (rest.empty()) {
            std::cout << "{\"error\":\"No action given. Use search/autocomplete/spellcheck/stats.\"}";
            return 1;
        }

        const std::string& action = rest[0];
        std::string arg = rest.size() > 1 ? rest[1] : "";

        if (action == "search") {
            std::cout << engine.searchJson(arg);
        } else if (action == "autocomplete") {
            std::cout << engine.autocompleteJson(arg);
        } else if (action == "spellcheck") {
            std::cout << engine.spellCheckJson(arg);
        } else if (action == "stats") {
            std::cout << engine.statsJson();
        } else {
            std::cout << "{\"error\":\"Unknown action: " << action << "\"}";
            return 1;
        }
        return 0;
    }

    // Original interactive mode: any plain file arguments are indexed first.
    for (int i = 1; i < argc; i++) {
        engine.addDocument(argv[i]);
    }

    engine.run();
    return 0;
}
