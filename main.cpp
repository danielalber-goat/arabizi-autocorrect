#include "dictionary.h"

#include <cctype>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Removes leading and trailing spaces from user input
string trim(string s) {
    int start = 0;
    while (start < (int)s.length() && isspace(s[start])) {
        start++;
    }
    int end = (int)s.length() - 1;
    while (end >= start && isspace(s[end])) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return s.substr(start, end - start + 1);
}

// Reads a line safely using getline so invalid input never causes an infinite loop
bool readLineSafe(string prompt, string& out) {
    cout << prompt;
    if (!getline(cin, out)) {
        return false; // End of input (EOF)
    }
    out = trim(out);
    return true;
}

// Checks that input is a valid integer within [minVal, maxVal]
bool readIntInRange(string prompt, int minVal, int maxVal, int& outVal) {
    while (true) {
        string line;
        if (!readLineSafe(prompt, line)) {
            return false;
        }
        if (line.empty()) {
            cout << "  [!] Input cannot be empty. Enter a number from "
                 << minVal << " to " << maxVal << ".\n";
            continue;
        }

        // Check every character is a digit (allow optional '-' at the start)
        bool valid = true;
        int start = 0;
        if (line[0] == '-') {
            if (line.length() == 1) valid = false;
            start = 1;
        }
        for (int i = start; i < (int)line.length(); i++) {
            if (!isdigit(line[i])) {
                valid = false;
                break;
            }
        }

        if (!valid) {
            cout << "  [!] Invalid input. Please enter a whole number.\n";
            continue;
        }

        // Convert digits manually to avoid overflow crashes
        long long value = 0;
        bool overflow = false;
        for (int i = start; i < (int)line.length(); i++) {
            value = value * 10 + (line[i] - '0');
            if (value > 1000000000LL) {
                overflow = true;
                break;
            }
        }
        if (line[0] == '-') {
            value = -value;
        }

        if (overflow || value < minVal || value > maxVal) {
            cout << "  [!] Number must be between " << minVal << " and " << maxVal << ".\n";
            continue;
        }

        outVal = (int)value;
        return true;
    }
}

// Reads a single non-empty word with no spaces
bool readSingleWord(string prompt, string& outWord) {
    while (true) {
        string line;
        if (!readLineSafe(prompt, line)) {
            return false;
        }
        if (line.empty()) {
            cout << "  [!] Word cannot be empty.\n";
            continue;
        }

        bool hasSpace = false;
        bool hasLetterOrDigit = false;
        for (int i = 0; i < (int)line.length(); i++) {
            if (isspace(line[i])) hasSpace = true;
            if (isalnum(line[i])) hasLetterOrDigit = true;
        }

        if (hasSpace) {
            cout << "  [!] Please enter a single word without spaces.\n";
            continue;
        }
        if (!hasLetterOrDigit) {
            cout << "  [!] Word must contain at least one letter or number.\n";
            continue;
        }

        outWord = line;
        return true;
    }
}

// Reads a yes/no answer from the user
bool readYesNo(string prompt, bool& outYes) {
    while (true) {
        string line;
        if (!readLineSafe(prompt, line)) {
            return false;
        }
        string lower = Dictionary::toLower(line);
        if (lower == "y" || lower == "yes") {
            outYes = true;
            return true;
        }
        if (lower == "n" || lower == "no") {
            outYes = false;
            return true;
        }
        cout << "  [!] Please enter 'y' or 'n'.\n";
    }
}

void printMenu(const Dictionary& dict) {
    cout << "\n========================================\n";
    cout << "   Arabizi Autocorrect & Learning Menu  \n";
    cout << "   Words in dictionary: " << dict.size();
    if (dict.hasUnsavedChanges()) {
        cout << " (unsaved changes)";
    } else {
        cout << " (saved)";
    }
    cout << "\n========================================\n";
    cout << "  1. Check a sentence (spellcheck + learning)\n";
    cout << "  2. Autocomplete a word (F6)\n";
    cout << "  3. Add a new word (F7)\n";
    cout << "  4. Delete a word (F7)\n";
    cout << "  5. Change preferred spelling (F7)\n";
    cout << "  6. Save dictionary to file (F7)\n";
    cout << "  7. Show top 10 most frequent words\n";
    cout << "  0. Exit\n";
    cout << "----------------------------------------\n";
}

// F2-F5 hook + F7 frequency learning
void handleCheckSentence(Dictionary& dict) {
    string sentence;
    if (!readLineSafe("Enter an Arabizi sentence to check: ", sentence)) return;
    if (sentence.empty()) {
        cout << "  [!] Sentence cannot be empty.\n";
        return;
    }

    // TODO (F2-F5): Add spellchecking and correction suggestions here later.
    // F7: Increase frequency of every dictionary word found in the sentence.
    vector<string> learned = dict.learnFromSentence(sentence);

    if (learned.empty()) {
        cout << "  No dictionary words matched in that sentence.\n";
    } else {
        cout << "  Updated frequency (+1) for: ";
        for (int i = 0; i < (int)learned.size(); i++) {
            if (i > 0) cout << ", ";
            cout << learned[i] << " (" << dict.getFrequency(learned[i]) << ")";
        }
        cout << "\n";
    }
}

// F6: Autocomplete
void handleAutocomplete(const Dictionary& dict) {
    string prefix;
    while (true) {
        if (!readLineSafe("Enter word prefix (at least 2 characters): ", prefix)) return;

        bool hasSpace = false;
        for (int i = 0; i < (int)prefix.length(); i++) {
            if (isspace(prefix[i])) hasSpace = true;
        }
        if (hasSpace) {
            cout << "  [!] Please enter a single prefix without spaces.\n";
            continue;
        }
        if ((int)prefix.length() < 2) {
            cout << "  [!] Prefix must be at least 2 characters long.\n";
            continue;
        }
        break;
    }

    vector<WordEntry> results = dict.autocomplete(prefix, 5);
    if (results.empty()) {
        cout << "  No dictionary words start with '" << Dictionary::toLower(prefix) << "'.\n";
    } else {
        cout << "  Top suggestions for '" << Dictionary::toLower(prefix) << "':\n";
        for (int i = 0; i < (int)results.size(); i++) {
            cout << "    " << (i + 1) << ". " << results[i].word
                 << " (freq: " << results[i].frequency << ")\n";
        }
    }
}

// F7: Add word
void handleAddWord(Dictionary& dict) {
    string word;
    if (!readSingleWord("Enter new word to add: ", word)) return;

    int freq = 1;
    if (!readIntInRange("Enter initial frequency (1 - 1000000): ", 1, 1000000, freq)) return;

    string msg;
    dict.addWord(word, freq, msg);
    cout << "  " << msg << "\n";
}

// F7: Delete word
void handleDeleteWord(Dictionary& dict) {
    string word;
    if (!readSingleWord("Enter word to delete: ", word)) return;

    string msg;
    dict.deleteWord(word, msg);
    cout << "  " << msg << "\n";
}

// F7: Change preferred spelling
void handleChangeSpelling(Dictionary& dict) {
    string oldWord;
    if (!readSingleWord("Enter existing word to rename: ", oldWord)) return;

    string newWord;
    if (!readSingleWord("Enter new preferred spelling: ", newWord)) return;

    string msg;
    dict.changePreferredSpelling(oldWord, newWord, msg);
    cout << "  " << msg << "\n";
}

// F7: Save dictionary
void handleSave(Dictionary& dict, string filename) {
    if (dict.saveToFile(filename)) {
        cout << "  Dictionary saved to '" << filename << "'.\n";
    } else {
        cout << "  [!] Could not save to '" << filename << "'.\n";
    }
}

void handleTopWords(const Dictionary& dict) {
    vector<WordEntry> top = dict.getTopWords(10);
    if (top.empty()) {
        cout << "  Dictionary is empty.\n";
        return;
    }
    cout << "  Top " << top.size() << " most frequent words:\n";
    for (int i = 0; i < (int)top.size(); i++) {
        cout << "    " << (i + 1) << ". " << top[i].word
             << " (freq: " << top[i].frequency << ")\n";
    }
}

int main() {
    string dictFile = "dictionary.txt";
    Dictionary dict;

    if (!dict.loadFromFile(dictFile)) {
        cout << "[!] Could not load '" << dictFile << "'. Starting with an empty dictionary.\n";
    } else {
        cout << "Loaded " << dict.size() << " words from '" << dictFile << "'.\n";
    }

    while (true) {
        printMenu(dict);
        int choice = -1;
        if (!readIntInRange("Select an option (0-7): ", 0, 7, choice)) {
            cout << "\nInput ended. Exiting.\n";
            break;
        }

        if (choice == 1) {
            handleCheckSentence(dict);
        } else if (choice == 2) {
            handleAutocomplete(dict);
        } else if (choice == 3) {
            handleAddWord(dict);
        } else if (choice == 4) {
            handleDeleteWord(dict);
        } else if (choice == 5) {
            handleChangeSpelling(dict);
        } else if (choice == 6) {
            handleSave(dict, dictFile);
        } else if (choice == 7) {
            handleTopWords(dict);
        } else if (choice == 0) {
            if (dict.hasUnsavedChanges()) {
                bool saveFirst = false;
                if (readYesNo("You have unsaved changes. Save before exiting? (y/n): ", saveFirst) && saveFirst) {
                    handleSave(dict, dictFile);
                }
            }
            cout << "Goodbye!\n";
            break;
        }
    }

    return 0;
}