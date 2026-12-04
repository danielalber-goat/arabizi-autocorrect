#include "dictionary.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace std;

// Helper function used by sort() to order words from highest frequency to lowest
bool compareByFrequency(const WordEntry& a, const WordEntry& b) {
    if (a.frequency != b.frequency) {
        return a.frequency > b.frequency;
    }
    return a.word < b.word; // Alphabetical tie-breaker
}

Dictionary::Dictionary() {
    unsavedChanges = false;
}

string Dictionary::toLower(string s) {
    for (int i = 0; i < (int)s.length(); i++) {
        s[i] = tolower(s[i]);
    }
    return s;
}

// F1: Load dictionary from text file (supports "word frequency" or "word,frequency")
bool Dictionary::loadFromFile(string filename) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        return false;
    }

    table = HashTable();
    unsavedChanges = false;

    string line;
    while (getline(inFile, line)) {
        // Remove Windows '\r' if present
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line[0] == '#') {
            continue; // skip category heading lines in dictionary.txt
        }

        // Allow comma-separated lines as well as space/tab-separated
        for (int i = 0; i < (int)line.length(); i++) {
            if (line[i] == ',') {
                line[i] = ' ';
            }
        }

        istringstream iss(line);
        string word;
        int freq = 1;

        if (!(iss >> word)) {
            continue;
        }
        if (!(iss >> freq) || freq < 1) {
            freq = 1;
        }

        table.insert(toLower(word), freq);
    }

    inFile.close();
    return table.getAllWords().size() > 0;
}

// F7: Save dictionary back to file so changes are kept next time
bool Dictionary::saveToFile(string filename) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        return false;
    }

    // Collect all words so we can save them sorted by frequency (most common first)
    vector<WordEntry> allWords = table.getAllWords();
    sort(allWords.begin(), allWords.end(), compareByFrequency);

    for (int i = 0; i < (int)allWords.size(); i++) {
        outFile << allWords[i].word << " " << allWords[i].frequency << "\n";
    }

    outFile.close();
    unsavedChanges = false;
    return true;
}

bool Dictionary::contains(string word) {
    WordEntry* entry = table.find(toLower(word));
    return entry != nullptr;
}

int Dictionary::getFrequency(string word) {
    WordEntry* entry = table.find(toLower(word));
    if (entry != nullptr) {
        return entry->frequency;
    }
    return 0;
}

int Dictionary::size() const {
    return (int)table.getAllWords().size();
}

bool Dictionary::hasUnsavedChanges() const {
    return unsavedChanges;
}

// F6: Autocomplete - find up to 5 words starting with prefix, most common first
vector<WordEntry> Dictionary::autocomplete(string prefix, int maxResults) const {
    string lowerPrefix = toLower(prefix);
    vector<WordEntry> matches;

    if ((int)lowerPrefix.length() < 2) {
        return matches;
    }

    vector<WordEntry> allWords = table.getAllWords();
    for (int i = 0; i < (int)allWords.size(); i++) {
        string w = allWords[i].word;
        if (w.length() >= lowerPrefix.length() &&
            w.substr(0, lowerPrefix.length()) == lowerPrefix) {
            matches.push_back(allWords[i]);
        }
    }

    sort(matches.begin(), matches.end(), compareByFrequency);

    if ((int)matches.size() > maxResults) {
        matches.resize(maxResults);
    }
    return matches;
}

// F7: Add a new word to the dictionary
bool Dictionary::addWord(string word, int frequency, string& message) {
    string lower = toLower(word);
    if (lower.empty()) {
        message = "Word cannot be empty.";
        return false;
    }
    if (frequency < 1) {
        message = "Frequency must be at least 1.";
        return false;
    }
    if (contains(lower)) {
        message = "'" + lower + "' is already in the dictionary.";
        return false;
    }

    table.insert(lower, frequency);
    unsavedChanges = true;
    message = "Added '" + lower + "' with frequency " + to_string(frequency) + ".";
    return true;
}

// F7: Delete a word from the dictionary
bool Dictionary::deleteWord(string word, string& message) {
    string lower = toLower(word);
    if (table.remove(lower)) {
        unsavedChanges = true;
        message = "Deleted '" + lower + "' from the dictionary.";
        return true;
    }

    message = "'" + lower + "' was not found in the dictionary.";
    return false;
}

// F7: Change the preferred spelling of an existing word
bool Dictionary::changePreferredSpelling(string oldWord, string newWord, string& message) {
    string oldLower = toLower(oldWord);
    string newLower = toLower(newWord);

    if (newLower.empty()) {
        message = "New spelling cannot be empty.";
        return false;
    }
    if (oldLower == newLower) {
        message = "New spelling is the same as the old spelling.";
        return false;
    }
    if (!contains(oldLower)) {
        message = "'" + oldLower + "' was not found in the dictionary.";
        return false;
    }
    if (contains(newLower)) {
        message = "'" + newLower + "' already exists in the dictionary.";
        return false;
    }

    int freq = getFrequency(oldLower);
    table.remove(oldLower);
    table.insert(newLower, freq);
    unsavedChanges = true;

    message = "Changed '" + oldLower + "' to '" + newLower + "' (frequency: " + to_string(freq) + ").";
    return true;
}

// F7: Raise frequency by 1 when a word is used in a checked sentence
bool Dictionary::recordWordUsed(string word) {
    string lower = toLower(word);
    if (table.increaseFrequency(lower)) {
        unsavedChanges = true;
        return true;
    }
    return false;
}

vector<string> Dictionary::learnFromSentence(string sentence) {
    vector<string> updatedWords;
    istringstream iss(sentence);
    string token;

    while (iss >> token) {
        // Remove punctuation from the start and end of the word
        int start = 0;
        while (start < (int)token.length() && !isalnum(token[start])) {
            start++;
        }
        int end = (int)token.length() - 1;
        while (end >= start && !isalnum(token[end])) {
            end--;
        }

        if (start <= end) {
            string cleanWord = toLower(token.substr(start, end - start + 1));
            if (recordWordUsed(cleanWord)) {
                updatedWords.push_back(cleanWord);
            }
        }
    }

    return updatedWords;
}

vector<WordEntry> Dictionary::getTopWords(int count) const {
    vector<WordEntry> allWords = table.getAllWords();
    sort(allWords.begin(), allWords.end(), compareByFrequency);

    if ((int)allWords.size() > count) {
        allWords.resize(count);
    }
    return allWords;
}