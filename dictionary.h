#ifndef DICTIONARY_H
#define DICTIONARY_H

#include <string>
#include <vector>
#include "HashTable.h"

using namespace std;

// Dictionary is the layer for loading, autocomplete, and learning on top of HashTable.
/*
 * F1 Frequency Method (1000 / 500 / 100 / 10 Tiers):
 * Initial frequencies in dictionary.txt are assigned using a 4-tier scale
 * based on how often each word appears in everyday Egyptian Arabizi chat:
 *   - 1000 : Very common words used in almost every conversation
 *            (e.g., pronouns, greetings, connectors like ana, mesh, 3ashan, ok)
 *   -  500 : Common daily verbs, questions, and expressions
 *            (e.g., 3ayez, bokra, ezayak, yalla, tamam)
 *   -  100 : Regular topic-specific words and common English loanwords
 *            (e.g., meeting, gam3a, shoghl, coffee)
 *   -   10 : Less frequent or situational words
 * Whenever a word is used in a checked sentence (F7), its frequency
 * increases by +1 so autocomplete and suggestions adapt to the user.
 */
class Dictionary {
private:
    HashTable table;
    bool unsavedChanges;

public:
    Dictionary();

    HashTable& getHashTable() { return table; }
    void markUnsaved() { unsavedChanges = true; }
    void printTableStats() const { table.printStats(); }

    // Helper to convert any string to lowercase
    static string toLower(string s);

    // F1: Load and save dictionary.txt
    bool loadFromFile(string filename);
    bool saveToFile(string filename);

    // Basic lookups (non-const because HashTable::find() updates probe statistics)
    bool contains(string word);
    int getFrequency(string word);
    int size() const;
    bool hasUnsavedChanges() const;

    // F6: Autocomplete (prefix of 2+ chars, returns up to 5 words, most common first)
    vector<WordEntry> autocomplete(string prefix, int maxResults = 5) const;

    // F7: Learning & dictionary editing
    bool addWord(string word, int frequency, string& message);
    bool deleteWord(string word, string& message);
    bool changePreferredSpelling(string oldWord, string newWord, string& message);

    // Increases frequency by 1 when a word appears in a checked sentence
    bool recordWordUsed(string word);
    vector<string> learnFromSentence(string sentence);

    // Returns the top N most frequent words (useful for testing/display)
    vector<WordEntry> getTopWords(int count = 10) const;
};

#endif