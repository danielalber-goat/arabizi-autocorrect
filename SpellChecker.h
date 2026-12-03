#ifndef SPELLCHECKER_H
#define SPELLCHECKER_H

#include "HashTable.h"
#include <string>
#include <vector>

using namespace std;

// Represents the spell-checking result for a single word token in a sentence.

struct WordCheckResult {
    string originalToken;
    string cleanedWord;
    string status;
    string preferredWord;
    string variantRule;
    vector<string> suggestions;
};

// Handles Arabizi spelling variation recognition (F3), sentence and file
// spell-checking (F4), and closeness + frequency ranked suggestions (F5).

class SpellChecker {
    private:
        HashTable &dictionary;

        string cleanedWord(const string& raw) const; // helper: strips punctuationa and converts txt to lowercase
        string collpaseElongation(const string& word, bool toSingle) const;  // (e.g., "kbeeeeeer" -> "kbeer")
        string getConsonantSkeleton(const string& word) const; // (e.g., "3ayz vs "3ayez"... etc)

        double weightedEditDistance(const string& a, const string &b) const; // computes weighted edit distance tailored to arabizi phonetics
        vector<pair<string, string>> generateRuleCandidates(const string& word) const; //helper: generates candidate rulebased transformations for F3

    public:
        SpellChecker(HashTable &dict);

        bool findVariant(const string& word, string& preferredOut, string& ruleOut); // F3 -> finds if a word is a known spelling variant of a dict entry. returns true if variant found, setting preferredOut and ruleOut
        vector<string> getSuggestions(const string& unknownWord) const; // F5 -> returns up to 3 ranked suggestions for an unkown word, or empty if none are close enough...
        WordCheckResult checkSingleWord(const string& rawToken); // Checks a single cleaned word and updates frequency is recognized
        void checkSentence(const string& sentence); // F4: checks every word in a line of text and prints a formatted result
        bool checkFile(const string& filePath); // F4 -> reads a .txt file and checks every sentence line by line
};

#endif