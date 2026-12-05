# Arabizi Autocorrect

A C++ console-based spell checker, autocorrect engine, and adaptive dictionary built for **Franco-Arabic (Arabizi)** text. Developed for **CSCE 1101 – Fundamentals of Computing II** at The American University in Cairo (AUC).



## Architecture & UML Class Diagram

The system separates storage, dictionary management, and linguistic spell-checking into three decoupled classes:
* **`Dictionary`** owns the `HashTable` instance (`composition`) and handles file I/O, frequency tiers, autocomplete, and dictionary edits.
* **`SpellChecker`** holds a non-owning reference (`association`) to the `HashTable` inside `Dictionary` to perform $O(1)$ exact lookups, apply 6 Arabizi variant rules, and rank weighted edit-distance suggestions.

```mermaid
classDiagram
    direction TB

    class WordEntry {
        <<struct>>
        +string word
        +int frequency
    }

    class WordCheckResult {
        <<struct>>
        +string originalToken
        +string cleanedWord
        +string status
        +string preferredWord
        +string variantRule
        +vector~string~ suggestions
    }

    class HashTable {
        -enum SlotState
        -struct Slot
        -vector~Slot~ table
        -int numWords
        -int numDeleted
        -int totalCollisions
        -int totalProbes
        -int totalSearches
        -int maxProbes
        -hashFunction(word: string) int
        -findIndex(word: string) int
        -resize() void
        +HashTable()
        +insert(word: string, frequency: int) bool
        +find(word: string) WordEntry*
        +remove(word: string) bool
        +increaseFrequency(word: string) bool
        +getAllWords() vector~WordEntry~
        +printStats() void
        +loadFromFile(path: string) bool
        +saveToFile(path: string) bool
    }

    class Dictionary {
        -HashTable table
        -bool unsavedChanges
        +Dictionary()
        +toLower(s: string)$ string
        +loadFromFile(filename: string) bool
        +saveToFile(filename: string) bool
        +contains(word: string) bool
        +getFrequency(word: string) int
        +size() int
        +hasUnsavedChanges() bool
        +getHashTable() HashTable&
        +markUnsaved() void
        +printTableStats() void
        +autocomplete(prefix: string, maxResults: int) vector~WordEntry~
        +addWord(word: string, frequency: int, message: string&) bool
        +deleteWord(word: string, message: string&) bool
        +changePreferredSpelling(oldWord: string, newWord: string, message: string&) bool
        +recordWordUsed(word: string) bool
        +learnFromSentence(sentence: string) vector~string~
        +getTopWords(count: int) vector~WordEntry~
    }

    class SpellChecker {
        -HashTable& dictionary
        -cleanedWord(raw: string) string
        -collpaseElongation(word: string, toSingle: bool) string
        -getConsonantSkeleton(word: string) string
        -weightedEditDistance(a: string, b: string) double
        -generateRuleCandidates(word: string) vector~pair~
        +SpellChecker(dict: HashTable&)
        +findVariant(word: string, preferredOut: string&, ruleOut: string&) bool
        +getSuggestions(unknownWord: string) vector~string~
        +checkSingleWord(rawToken: string) WordCheckResult
        +checkSentence(sentence: string) void
        +checkFile(filePath: string) bool
    }

    Dictionary *-- HashTable : owns (composition)
    SpellChecker --> HashTable : queries & updates (reference)
    HashTable o-- WordEntry : stores
    SpellChecker ..> WordCheckResult : returns
```

## Features

* **Custom Linear-Probing Hash Table (`HashTable`):** Implements open addressing with linear probing, lazy deletion (tombstones), a base-31 polynomial rolling hash function suited for alphanumeric Arabizi tokens, automatic resizing at load factor $> 0.5$, and live probe/collision diagnostics.
* **Arabizi Spelling Variant Recognition (`SpellChecker`):** Automatically recognizes 6 common Franco-Arabic spelling variations and maps them to their preferred dictionary form:
  1. **Elongation removal:** `kbeeeer` $\rightarrow$ `kbeer`, `la222` $\rightarrow$ `la2`
  2. **Number/letter phonetic swaps:** `aayez` $\rightarrow$ `3ayez`, `habibi` $\rightarrow$ `7abibi`, `khalas` $\rightarrow$ `5alas`
  3. **Phonetic & long-vowel digraphs:** `kbir` $\rightarrow$ `kbeer`, `chokran` $\rightarrow$ `shokran`, `rou7t` $\rightarrow$ `ro7t`
  4. **Short vowel omission/insertion (Consonant Skeleton):** `3ayz` / `msh` $\rightarrow$ `3ayez` / `mesh`
  5. **Definite article prefix variations:** `almeeting` $\rightarrow$ `elmeeting`
  6. **Feminine word-ending variations:** `7elwah` $\rightarrow$ `7elwa`
* **Weighted Edit Distance Suggestions:** Ranks up to 3 correction candidates for unknown words using a custom Arabizi-aware Levenshtein distance (lower substitution penalties for phonetic/digit pairs) combined with word frequency:
  $$\text{Score} = \frac{\log_2(\text{frequency} + 2)}{\max(\text{distance}, 0.25)^2}$$
* **Sentence & Batch File Spell-Checking:** Checks interactive console sentences or entire `.txt` files line by line while ignoring punctuation and letter casing.
* **Frequency-Ranked Autocomplete:** Suggests up to 5 completions for prefixes of 2+ characters, ordered from highest to lowest usage frequency.
* **Adaptive Learning & Dictionary Management:** Automatically increments word frequencies upon usage, and supports adding words, deleting words, updating preferred spellings, and persisting changes to `dictionary.txt`.

## Project Structure

```text
├── main.cpp              # Console UI, input validation, and design documentation
├── HashTable.h           # Custom open-addressing hash table class definition
├── HashTable.cpp         # Hash function, linear probing, resizing, and stats
├── dictionary.h          # Dictionary wrapper class definition
├── dictionary.cpp        # File I/O, autocomplete, and frequency learning
├── SpellChecker.h        # Spell checker and variant engine class definition
├── SpellChecker.cpp      # Variant rules, consonant skeleton, weighted edit distance
├── dictionary.txt        # 300+ Egyptian Arabizi words with 4-tier frequencies
├── test_sentences.txt    # 15+ test sentences covering all features and edge cases
└── README.md             # Project documentation & UML diagram
```

## Compilation & Running

Compile all source files using any standard C++17 compiler (such as `g++` or `clang++`):

```bash
g++ -std=c++17 -Wall -Wextra main.cpp HashTable.cpp dictionary.cpp SpellChecker.cpp -o arabizi_autocorrect
```

Run the executable from the project root directory (so it locates `dictionary.txt` via relative path):

```bash
./arabizi_autocorrect
```

*(On Windows, run `arabizi_autocorrect.exe`)*

## Dictionary Frequency Tiers

Initial word frequencies in `dictionary.txt` follow a 4-tier scale:
* **`1000`:** Core conversational words (pronouns, greetings, connectors like `ana`, `mesh`, `3ashan`).
* **`500`:** Common daily verbs and expressions (`3ayez`, `bokra`, `yalla`, `tamam`).
* **`100`:** Topic-specific words and common English chat loanwords (`gam3a`, `shoghl`, `meeting`).
* **`10`:** Situational or less frequent terms.


## Team Members

* **Adham Khater** – 900252954
* **Daniel Hakim** – 900262801
* **Daniel Alber** – 900263185