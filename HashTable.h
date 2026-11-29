#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <vector>

struct WordEntry
{
    std::string word;
    int frequency;
};
// Stores the dictionary using open addressing with linear probing.
// Deleted words leave a tombstone so other searches don't break.
class HashTable
{
private:
    enum SlotState
    {
        EMPTY,
        OCCUPIED,
        DELETED
    };

    struct Slot
    {
        WordEntry entry;
        SlotState state;
    };

    std::vector<Slot> table;
    int numWords;
    int numDeleted;

    int totalCollisions;
    int totalProbes;
    int totalSearches;
    int maxProbes;
    int hashFunction(const std::string &word) const;
    int findIndex(const std::string &word);
    void resize();

public:
    HashTable();

    bool insert(const std::string &word, int frequency);
    WordEntry *find(const std::string &word);
    bool remove(const std::string &word);
    bool increaseFrequency(const std::string &word);
    std::vector<WordEntry> getAllWords() const;
    void printStats() const;
    bool loadFromFile(const std::string &path);
    bool saveToFile(const std::string &path) const;
};

#endif
