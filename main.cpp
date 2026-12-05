
/*
 * ============================================================================
 * CSCE 1101 - Fundamentals of Computing II | Assignment 2: Arabizi Autocorrect
 * ============================================================================
 * Team Members:
 *   - Member 1: Adham Khater - 900252954
 *   - Member 2: Daniel Hakim — 900262801
 *   - Member 3: Daniel Alber — 900263185
 *
 * Program Overview:
 *   A console-based Franco-Arabic (Arabizi) spell checker, autocorrect, and
 *   adaptive dictionary system backed by a custom linear-probing hash table.
 *
 * Feature Map (F1 - F8):
 *   - F1 (Dictionary & Frequencies): dictionary.txt, Dictionary::loadFromFile(),
 *     Dictionary::saveToFile() in dictionary.cpp (4-tier frequency scale: 1000,
 *     500, 100, 10).
 *   - F2 (Custom Hash Table): HashTable class in HashTable.h / HashTable.cpp
 *     (polynomial rolling hash base 31, linear probing, tombstones, auto-resize
 *     at load factor > 0.5, printStats()).
 *   - F3 (Spelling Variants): SpellChecker::findVariant(), generateRuleCandidates(),
 *     collpaseElongation(), getConsonantSkeleton() in SpellChecker.cpp (6 variation
 *     rules: elongation, number/letter swaps, phonetic digraphs, short vowel
 *     omission, al-/el- prefix, -a/-ah endings).
 *   - F4 (Sentence & File Checking): SpellChecker::checkSingleWord(), checkSentence(),
 *     checkFile() in SpellChecker.cpp.
 *   - F5 (Ranked Suggestions): SpellChecker::weightedEditDistance(), getSuggestions()
 *     in SpellChecker.cpp (score = log2(freq + 2) / distance^2 with cutoff).
 *   - F6 (Autocomplete): Dictionary::autocomplete() in dictionary.cpp.
 *   - F7 (Learning & Editing): Dictionary::addWord(), deleteWord(),
 *     changePreferredSpelling(), recordWordUsed() in dictionary.cpp.
 *   - F8 (User Interface): Menu loop & validated input helpers in main.cpp.
 *
 * Compile & Run:
 *   g++ -std=c++17 -Wall main.cpp HashTable.cpp dictionary.cpp SpellChecker.cpp -o arabizi
 *   ./arabizi
 *
 * Known Limitations:
 *   - Consonant skeleton matching can occasionally match distinct root words if
 *     they share identical consonants and similar lengths.
 *
 * AI Usage Log:
 * 
 * - Tool Used: Google Gemini
 *   - What We Asked For:
 *       1. Debugging and integration help to connect our completed SpellChecker
 *          and HashTable classes to the console menu in main.cpp, and fixing
 *          redefinition compiler errors during integration.
 *       2. Ideas for 18 Arabizi test sentences covering our 6 spelling variant
 *          rules, edge cases, and unknown words, plus a README.md template with
 *          a Mermaid UML diagram.
 *   - What We Used & How We Changed It:
 *       1. Used the getter/helper snippet (getHashTable(), markUnsaved(),
 *          printTableStats()) to link Dictionary and SpellChecker, and updated
 *          HashTable::findIndex() to track probe counts on failed lookups as well
 *          as hits. Cleaned up duplicate function definitions and integrated the
 *          new menu options into our existing input-validated menu loop in main.cpp.
 *       2. Reviewed and verified the generated test sentences against our own
 *          dictionary.txt entries so every rule triggered accurately, and customized
 *          the README.md and Mermaid UML diagram to match our exact class signatures
 *          and team details.
 * ============================================================================
 */

#include "dictionary.h"

#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "SpellChecker.h"
#include "dictionary.h"

using namespace std;

// Removes leading and trailing spaces from user input
string trim(string s) {
    int start = 0;
    while (start < (int)s.length() && isspace((unsigned char)s[start])) {
        start++;
    }
    int end = (int)s.length() - 1;
    while (end >= start && isspace((unsigned char)s[end])) {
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

        bool valid = true;
        int start = 0;
        if (line[0] == '-') {
            if (line.length() == 1) valid = false;
            start = 1;
        }
        for (int i = start; i < (int)line.length(); i++) {
            if (!isdigit((unsigned char)line[i])) {
                valid = false;
                break;
            }
        }

        if (!valid) {
            cout << "  [!] Invalid input. Please enter a whole number.\n";
            continue;
        }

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
            if (isspace((unsigned char)line[i])) hasSpace = true;
            if (isalnum((unsigned char)line[i])) hasLetterOrDigit = true;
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
    cout << (dict.hasUnsavedChanges() ? " (unsaved changes)" : " (saved)");
    cout << "\n========================================\n";
    cout << "  1. Check a sentence (F3, F4, F5, F7)\n";
    cout << "  2. Check a text file (F4, F7)\n";
    cout << "  3. Autocomplete a word (F6)\n";
    cout << "  4. Add a new word (F7)\n";
    cout << "  5. Delete a word (F7)\n";
    cout << "  6. Change preferred spelling (F7)\n";
    cout << "  7. Show hash table statistics (F2)\n";
    cout << "  8. Save dictionary to file (F7)\n";
    cout << "  9. Show top 10 most frequent words\n";
    cout << "  0. Exit\n";
    cout << "----------------------------------------\n";
}

// F3, F4, F5, F7: Spell-check a sentence and increment matched word frequencies
void handleCheckSentence(Dictionary& dict, SpellChecker& checker) {
    string sentence;
    if (!readLineSafe("Enter an Arabizi sentence to check: ", sentence)) return;
    if (sentence.empty()) {
        cout << "  [!] Sentence cannot be empty.\n";
        return;
    }
    checker.checkSentence(sentence);
    dict.markUnsaved();
}

// F4, F7: Spell-check all sentences in a file
void handleCheckFile(Dictionary& dict, SpellChecker& checker) {
    string filePath;
    if (!readLineSafe("Enter path to text file (e.g., test_sentences.txt): ", filePath)) return;
    if (filePath.empty()) {
        cout << "  [!] File path cannot be empty.\n";
        return;
    }
    if (!checker.checkFile(filePath)) {
        cout << "  [!] Could not open file '" << filePath << "'.\n";
    } else {
        dict.markUnsaved();
    }
}

// F6: Autocomplete
void handleAutocomplete(const Dictionary& dict) {
    string prefix;
    while (true) {
        if (!readLineSafe("Enter word prefix (at least 2 characters): ", prefix)) return;

        bool hasSpace = false;
        for (int i = 0; i < (int)prefix.length(); i++) {
            if (isspace((unsigned char)prefix[i])) hasSpace = true;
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

    SpellChecker checker(dict.getHashTable());

    while (true) {
        printMenu(dict);
        int choice = -1;
        if (!readIntInRange("Select an option (0-9): ", 0, 9, choice)) {
            cout << "\nInput ended. Exiting.\n";
            break;
        }

        if (choice == 1) {
            handleCheckSentence(dict, checker);
        } else if (choice == 2) {
            handleCheckFile(dict, checker);
        } else if (choice == 3) {
            handleAutocomplete(dict);
        } else if (choice == 4) {
            handleAddWord(dict);
        } else if (choice == 5) {
            handleDeleteWord(dict);
        } else if (choice == 6) {
            handleChangeSpelling(dict);
        } else if (choice == 7) {
            cout << "\n--- Hash Table Statistics ---\n";
            dict.printTableStats();
        } else if (choice == 8) {
            handleSave(dict, dictFile);
        } else if (choice == 9) {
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