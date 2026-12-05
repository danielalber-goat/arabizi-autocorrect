#include "HashTable.h"
#include <iostream>
#include <fstream>

const int START_SIZE = 101;
const double MAX_LOAD = 0.5;

HashTable::HashTable()
{
    table.resize(START_SIZE);
    for (int i = 0; i < START_SIZE; i++)
    {
        table[i].state = EMPTY;
        table[i].entry.frequency = 0;
    }
    numWords = 0;
    numDeleted = 0;
    totalCollisions = 0;
    totalProbes = 0;
    totalSearches = 0;
    maxProbes = 0;
}
// Hash function: hash = hash * 31,(31 because prime) + character code, for every character.
// It works on digits too (like 3ayez), because each digit has its own code.
// Multiplying by 31 makes the order of letters matter.
int HashTable::hashFunction(const std::string &word) const
{
    unsigned int hash = 0;
    for (int i = 0; i < (int)word.size(); i++)
    {
        hash = hash * 31 + (unsigned char)word[i];
    }
    return (int)(hash % table.size());
}
int HashTable::findIndex(const std::string &word)
{
    int size = table.size();
    int index = hashFunction(word);
    int probes = 0;

    for (int i = 0; i < size; i++)
    {
        probes++;
        if (table[index].state == EMPTY)
        {
            totalSearches++;
            totalProbes += probes;
            if (probes > maxProbes)
            {
                maxProbes = probes;
            }
            return -1;
        }
        if (table[index].state == OCCUPIED && table[index].entry.word == word)
        {
            totalSearches++;
            totalProbes += probes;
            if (probes > maxProbes)
            {
                maxProbes = probes;
            }
            return index;
        }
        index = (index + 1) % size;
    }
    return -1;
}
bool HashTable::insert(const std::string &word, int frequency)
{
    if (findIndex(word) != -1)
    {
        return false;
    }

    if ((double)(numWords + numDeleted + 1) / table.size() > MAX_LOAD)
    {
        resize();
    }

    int index = hashFunction(word);
    while (table[index].state == OCCUPIED)
    {
        totalCollisions++;
        index = (index + 1) % table.size();
    }

    if (table[index].state == DELETED)
    {
        numDeleted--;
    }
    table[index].entry.word = word;
    table[index].entry.frequency = frequency;
    table[index].state = OCCUPIED;
    numWords++;
    return true;
}
void HashTable::resize()
{
    std::vector<Slot> old = table;
    int oldSize = old.size();
    int newSize = oldSize * 2 + 1;

    table.clear();
    table.resize(newSize);
    for (int i = 0; i < newSize; i++)
    {
        table[i].state = EMPTY;
    }
    numWords = 0;
    numDeleted = 0;

    for (int i = 0; i < oldSize; i++)
    {
        if (old[i].state == OCCUPIED)
        {
            insert(old[i].entry.word, old[i].entry.frequency);
        }
    }
}
WordEntry *HashTable::find(const std::string &word)
{
    int index = findIndex(word);
    if (index == -1)
    {
        return nullptr;
    }
    return &table[index].entry;
}
bool HashTable::remove(const std::string &word)
{
    int index = findIndex(word);
    if (index == -1)
    {
        return false;
    }
    table[index].state = DELETED;
    numWords--;
    numDeleted++;
    return true;
}
bool HashTable::increaseFrequency(const std::string &word)
{
    int index = findIndex(word);
    if (index == -1)
    {
        return false;
    }
    table[index].entry.frequency++;
    return true;
}

std::vector<WordEntry> HashTable::getAllWords() const
{
    std::vector<WordEntry> result;
    for (int i = 0; i < (int)table.size(); i++)
    {
        if (table[i].state == OCCUPIED)
        {
            result.push_back(table[i].entry);
        }
    }
    return result;
}
bool HashTable::loadFromFile(const std::string &path)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return false;
    }

    std::string word;
    int frequency;
    while (file >> word >> frequency)
    {
        insert(word, frequency);
    }
    file.close();
    return true;
}
bool HashTable::saveToFile(const std::string &path) const
{
    std::ofstream file(path);
    if (!file.is_open())
    {
        return false;
    }

    for (int i = 0; i < (int)table.size(); i++)
    {
        if (table[i].state == OCCUPIED)
        {
            file << table[i].entry.word << " " << table[i].entry.frequency << std::endl;
        }
    }
    file.close();
    return true;
}

void HashTable::printStats() const
{
    std::cout << "Number of words: " << numWords << std::endl;
    std::cout << "Table size: " << table.size() << std::endl;
    std::cout << "Load factor: " << (double)numWords / table.size() << std::endl;
    std::cout << "Total collisions: " << totalCollisions << std::endl;

    double average = 0;
    if (totalSearches > 0)
    {
        average = (double)totalProbes / totalSearches;
    }
    std::cout << "Average probes: " << average << std::endl;
    std::cout << "Max probes: " << maxProbes << std::endl;
}

