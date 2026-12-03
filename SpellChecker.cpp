#include "SpellChecker.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cmath>
#include <algorithm>


/*
 * SpellChecker.cpp
 * ----------------
 * Handles all the spell-checking logic (F3, F4, F5):
 * - Cleans up input tokens (strips punctuation, ignores case)
 - - Catches 6 types of Arabizi spelling variants (numbers, elongation, dropped vowels, etc.)
-      = 1. Elongated / repeated letters (e.g. "kbeeeer" -> "kbeer", "la222" -> "la2")
-      = 2. Arabizi number <-> letter swaps (e.g. "aayez" -> "3ayez", "habibi" -> "7abibi", "khalas" -> "5alas")
-      = 3. Phonetic digraph & long-vowel equivalents (e.g. "kbir" -> "kbeer", "rou7t" -> "ro7t", "chokran" -> "shokran")
-      = 4. Short vowel omission / insertion (e.g. "3ayz" -> "3ayez", "msh" / "mish" -> "mesh")
-      = 5. Definite article prefix swaps (e.g. "almeeting" -> "elmeeting")
-      = 6. Feminine / word-ending variations (e.g. "7elwah" -> "7elwa", "kwayesah" -> "kwayesa")
 * - Checks full sentences or whole text files word by word and bumps frequency on hits
 * - Ranks up to 3 close suggestions for unknown words using weighted edit distance + frequency
 */


using namespace std;

SpellChecker::SpellChecker(HashTable &dict) : dictionary(dict) {}

// strips punctuation and converts all letters to lowercase while keeping arabizi digits (2,3,5,7,8,9)
string SpellChecker::cleanedWord(const string &raw) const
{
    string cleaned;
    for (int i = 0; i < (int)raw.size(); i++)
    {
        unsigned char c = (unsigned char)raw[i];
        if (isalnum(c))
        {
            cleaned += (char)tolower(c);
        }
    }
    return cleaned;
}

// variation 1: elongation / repeated letters ("yaaa" -> "ya", "kbeeeer" -> "kbeer")
// an elongated word might collapse into 1 or 2 letters, toSingle controls the max run length
string SpellChecker::collpaseElongation(const string &word, bool toSingle) const
{
    if (word.empty())
        return word;

    string result;
    int count = 1;
    result += word[0];
    int maxRepeat = toSingle ? 1 : 2;

    for (int i = 1; i < (int)word.size(); i++)
    {
        if (word[i] == word[i - 1])
        {
            count++;
            if (count <= maxRepeat)
            {
                result += word[i];
            }
        }
        else
        {
            count = 1;
            result += word[i];
        }
    }
    return result;
}

// variation 4: short vowel omission/insertion ("3ayz" vs "3ayez", "msh" vs "mesh")
// keeps 1st char (even if vowel or digit) and strips internal vowels (a, e, i, o, u)
// collapses consecutive duplicate consonants so "ktier" and "kteer" give the same skeleton "ktr"
string SpellChecker::getConsonantSkeleton(const string &word) const
{
    if (word.empty())
        return word;

    string skeleton;
    skeleton += word[0];

    for (int i = 1; i < (int)word.size(); i++)
    {
        char c = word[i];
        if (c != 'a' && c != 'e' && c != 'i' && c != 'o' && c != 'u')
        {
            if (skeleton.back() != c)
            {
                skeleton += c;
            }
        }
    }
    return skeleton;
}

// helper to replace single and all occurrences of a substring in a string
static void addReplacedCandidates(const string &base, const string &from, const string &to,
                                  const string &ruleLabel,
                                  vector<pair<string, string>> &out)
{
    size_t pos = 0;
    while ((pos = base.find(from, pos)) != string::npos)
    {
        string modified = base;
        modified.replace(pos, from.length(), to);
        out.push_back({modified, ruleLabel});
        pos += from.length();
    }

    // also try swapping every match at once (e.g. "7abibti" -> "habibti")
    string allReplaced = base;
    pos = 0;
    bool changed = false;
    while ((pos = allReplaced.find(from, pos)) != string::npos)
    {
        allReplaced.replace(pos, from.length(), to);
        pos += to.length();
        changed = true;
    }

    if (changed)
    {
        out.push_back({allReplaced, ruleLabel});
    }
}

// generates candidate spellings using arabizi transformation rules (types 1, 2, 3, 5, 6)
vector<pair<string, string>> SpellChecker::generateRuleCandidates(const string &word) const
{
    vector<pair<string, string>> candidates;

    string doubleCollapsed = collpaseElongation(word, false);
    if (doubleCollapsed != word)
    {
        candidates.push_back({doubleCollapsed, "Elongation removal"});
    }

    string singleCollapsed = collpaseElongation(word, true);
    if (singleCollapsed != word)
    {
        candidates.push_back({singleCollapsed, "Elongation removal"});
    }

    // run rules on the original and de-elongated versions so stacked typos still match
    vector<string> bases = {word};
    if (doubleCollapsed != word)
        bases.push_back(doubleCollapsed);
    if (singleCollapsed != word && singleCollapsed != doubleCollapsed)
        bases.push_back(singleCollapsed);

    for (int i = 0; i < (int)bases.size(); i++)
    {
        const string &b = bases[i];

        // variation 2: number-to-letter and letter-to-number substitutions
        addReplacedCandidates(b, "a", "3", "Number/letter substitution (3 <-> a)", candidates);
        addReplacedCandidates(b, "3", "a", "Number/letter substitution (3 <-> a)", candidates);
        addReplacedCandidates(b, "h", "7", "Number/letter substitution (7 <-> h)", candidates);
        addReplacedCandidates(b, "7", "h", "Number/letter substitution (7 <-> h)", candidates);
        addReplacedCandidates(b, "kh", "5", "Number/letter substitution (5 <-> kh)", candidates);
        addReplacedCandidates(b, "5", "kh", "Number/letter substitution (5 <-> kh)", candidates);
        addReplacedCandidates(b, "a", "2", "Number/letter substitution (2 <-> a/e)", candidates);
        addReplacedCandidates(b, "e", "2", "Number/letter substitution (2 <-> a/e)", candidates);
        addReplacedCandidates(b, "2", "a", "Number/letter substitution (2 <-> a/e)", candidates);
        addReplacedCandidates(b, "2", "e", "Number/letter substitution (2 <-> a/e)", candidates);
        addReplacedCandidates(b, "q", "9", "Number/letter substitution (9 <-> q/s)", candidates);
        addReplacedCandidates(b, "s", "9", "Number/letter substitution (9 <-> q/s)", candidates);
        addReplacedCandidates(b, "9", "q", "Number/letter substitution (9 <-> q/s)", candidates);
        addReplacedCandidates(b, "gh", "8", "Number/letter substitution (8 <-> gh)", candidates);
        addReplacedCandidates(b, "8", "gh", "Number/letter substitution (8 <-> gh)", candidates);

        // variation 3: digraph and long-vowel phonetic equivalents
        addReplacedCandidates(b, "ch", "sh", "Phonetic digraph (sh <-> ch)", candidates);
        addReplacedCandidates(b, "sh", "ch", "Phonetic digraph (sh <-> ch)", candidates);
        addReplacedCandidates(b, "ou", "u", "Vowel digraph (ou/oo <-> u)", candidates);
        addReplacedCandidates(b, "oo", "u", "Vowel digraph (ou/oo <-> u)", candidates);
        addReplacedCandidates(b, "u", "ou", "Vowel digraph (ou/oo <-> u)", candidates);
        addReplacedCandidates(b, "ee", "i", "Vowel digraph (ee/ei <-> i)", candidates);
        addReplacedCandidates(b, "ei", "i", "Vowel digraph (ee/ei <-> i)", candidates);
        addReplacedCandidates(b, "ie", "ee", "Vowel digraph (ie <-> ee)", candidates);
        addReplacedCandidates(b, "i", "ee", "Vowel digraph (ee/ei <-> i)", candidates);
        addReplacedCandidates(b, "th", "s", "Phonetic consonant (th <-> s/z)", candidates);
        addReplacedCandidates(b, "th", "z", "Phonetic consonant (th <-> s/z)", candidates);
        addReplacedCandidates(b, "ph", "f", "Phonetic consonant (ph <-> f)", candidates);

        // variation 5: definite article prefix ("al-" <-> "el-")
        if (b.size() > 3 && b.substr(0, 2) == "al")
        {
            candidates.push_back({"el" + b.substr(2), "Definite article prefix (al- <-> el-)"});
        }
        else if (b.size() > 3 && b.substr(0, 2) == "el")
        {
            candidates.push_back({"al" + b.substr(2), "Definite article prefix (al- <-> el-)"});
        }

        // variation 6: feminine / word-ending variations ("-ah" <-> "-a")
        if (b.size() > 3 && b.substr(b.size() - 2) == "ah")
        {
            candidates.push_back({b.substr(0, b.size() - 1), "Ending variation (-ah <-> -a)"});
        }
        else if (b.size() > 2 && b.back() == 'a')
        {
            candidates.push_back({b + "h", "Ending variation (-a <-> -ah)"});
        }
    }

    return candidates;
}

// F3: checks if 'word' matches a dict word under any of the 6 variations
bool SpellChecker::findVariant(const string &word, string &preferredOut, string &ruleOut)
{
    // pass 1: direct rule-based swaps checked in O(1) via hash table lookup
    vector<pair<string, string>> candidates = generateRuleCandidates(word);
    for (int i = 0; i < (int)candidates.size(); i++)
    {
        WordEntry *match = dictionary.find(candidates[i].first);
        if (match != nullptr)
        {
            preferredOut = match->word;
            ruleOut = candidates[i].second;
            return true;
        }
    }

    // pass 2: short vowel omission/insertion (variation 4) using consonant skeletons
    // skip 2-letter words so tiny words don't falsely collide
    if (word.size() >= 3)
    {
        string targetSkeleton = getConsonantSkeleton(word);
        if (targetSkeleton.size() >= 2)
        {
            vector<WordEntry> allWords = dictionary.getAllWords();
            WordEntry *bestMatch = nullptr;

            for (int i = 0; i < (int)allWords.size(); i++)
            {
                // skip words with wildly different lengths
                int lenDiff = abs((int)allWords[i].word.size() - (int)word.size());
                if (lenDiff <= 2 && getConsonantSkeleton(allWords[i].word) == targetSkeleton)
                {
                    if (bestMatch == nullptr || allWords[i].frequency > bestMatch->frequency)
                    {
                        bestMatch = &allWords[i];
                    }
                }
            }

            if (bestMatch != nullptr)
            {
                preferredOut = bestMatch->word;
                ruleOut = "Short vowel omission/insertion";
                return true;
            }
        }
    }

    return false;
}

// weighted edit distance: common arabizi swaps (3<->a, 7<->h, vowel changes) cost ~0.35-0.45
// instead of a full 1.0 penalty like random typos
double SpellChecker::weightedEditDistance(const string &a, const string &b) const
{
    int n = (int)a.size();
    int m = (int)b.size();
    vector<vector<double>> dp(n + 1, vector<double>(m + 1, 0.0));

    for (int i = 0; i <= n; i++)
        dp[i][0] = i * 1.0;
    for (int j = 0; j <= m; j++)
        dp[0][j] = j * 1.0;

    auto isVowel = [](char c) {
        return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
    };

    auto subCost = [&](char c1, char c2) -> double {
        if (c1 == c2)
            return 0.0;
        // common arabizi phonetic/number swaps get a lighter penalty
        if ((c1 == '3' && c2 == 'a') || (c1 == 'a' && c2 == '3'))
            return 0.35;
        if ((c1 == '7' && c2 == 'h') || (c1 == 'h' && c2 == '7'))
            return 0.35;
        if ((c1 == '2' && (c2 == 'a' || c2 == 'e')) || ((c1 == 'a' || c1 == 'e') && c2 == '2'))
            return 0.35;
        if ((c1 == '9' && (c2 == 'q' || c2 == 's')) || ((c1 == 'q' || c1 == 's') && c2 == '9'))
            return 0.4;
        if (isVowel(c1) && isVowel(c2))
            return 0.45;
        return 1.0;
    };

    for (int i = 1; i <= n; i++)
    {
        for (int j = 1; j <= m; j++)
        {
            double del = dp[i - 1][j] + 1.0;
            double ins = dp[i][j - 1] + 1.0;
            double sub = dp[i - 1][j - 1] + subCost(a[i - 1], b[j - 1]);
            dp[i][j] = min({del, ins, sub});
        }
    }

    return dp[n][m];
}

// F5: ranks suggestions by combining closeness (weighted edit distance) + word frequency
// score = log2(frequency + 2) / (distance^2), drops anything past the distance cutoff
vector<string> SpellChecker::getSuggestions(const string &unknownWord) const
{
    vector<string> topSuggestions;
    if (unknownWord.empty())
        return topSuggestions;

    // tighter cutoff for short words so they don't match random 3-letter words
    double maxAllowedDistance = (unknownWord.size() <= 4) ? 1.5 : 2.3;

    struct ScoredCandidate
    {
        string word;
        double score;
    };

    vector<ScoredCandidate> candidates;
    vector<WordEntry> allWords = dictionary.getAllWords();

    for (int i = 0; i < (int)allWords.size(); i++)
    {
        // quick length check before running full DP
        if (abs((int)allWords[i].word.size() - (int)unknownWord.size()) > 3)
            continue;

        double dist = weightedEditDistance(unknownWord, allWords[i].word);
        if (dist <= maxAllowedDistance)
        {
            double safeDist = max(dist, 0.25);
            double freqWeight = log2((double)allWords[i].frequency + 2.0);
            double score = freqWeight / (safeDist * safeDist);
            candidates.push_back({allWords[i].word, score});
        }
    }

    // sort highest score first
    sort(candidates.begin(), candidates.end(), [](const ScoredCandidate &a, const ScoredCandidate &b) {
        return a.score > b.score;
    });

    int limit = min(3, (int)candidates.size());
    for (int i = 0; i < limit; i++)
    {
        topSuggestions.push_back(candidates[i].word);
    }

    return topSuggestions;
}

// checks a single token: exact match -> variant -> unknown + suggestions
// also bumps word frequency in the hash table when matched (F7)
WordCheckResult SpellChecker::checkSingleWord(const string &rawToken)
{
    WordCheckResult res;
    res.originalToken = rawToken;
    res.cleanedWord = cleanedWord(rawToken);

    if (res.cleanedWord.empty())
    {
        res.status = "IGNORED";
        return res;
    }

    // 1. exact match check
    WordEntry *exact = dictionary.find(res.cleanedWord);
    if (exact != nullptr)
    {
        res.status = "CORRECT";
        res.preferredWord = exact->word;
        dictionary.increaseFrequency(exact->word);
        return res;
    }

    // 2. variant check (F3)
    string preferred;
    string rule;
    if (findVariant(res.cleanedWord, preferred, rule))
    {
        res.status = "VARIANT";
        res.preferredWord = preferred;
        res.variantRule = rule;
        dictionary.increaseFrequency(preferred);
        return res;
    }

    // 3. unknown word -> grab up to 3 suggestions (F5)
    res.status = "UNKNOWN";
    res.suggestions = getSuggestions(res.cleanedWord);
    return res;
}

// F4: checks an entire sentence and prints word-by-word results
void SpellChecker::checkSentence(const string &sentence)
{
    istringstream iss(sentence);
    string token;
    bool hasWords = false;

    cout << "\nSentence: \"" << sentence << "\"\n";
    while (iss >> token)
    {
        WordCheckResult res = checkSingleWord(token);
        if (res.status == "IGNORED")
            continue;

        hasWords = true;
        cout << "  - " << res.cleanedWord << ": ";
        if (res.status == "CORRECT")
        {
            cout << "Correct\n";
        }
        else if (res.status == "VARIANT")
        {
            cout << "Variant of \"" << res.preferredWord << "\" (" << res.variantRule << ")\n";
        }
        else
        {
            cout << "Unknown -> ";
            if (res.suggestions.empty())
            {
                cout << "No close suggestions found.\n";
            }
            else
            {
                cout << "Did you mean: ";
                for (int i = 0; i < (int)res.suggestions.size(); i++)
                {
                    cout << res.suggestions[i];
                    if (i + 1 < (int)res.suggestions.size())
                        cout << ", ";
                }
                cout << "?\n";
            }
        }
    }

    if (!hasWords)
    {
        cout << "  (No valid words found in input.)\n";
    }
}

// F4: checks every non-empty line in a text file
bool SpellChecker::checkFile(const string &filePath)
{
    ifstream file(filePath);
    if (!file.is_open())
    {
        return false;
    }

    string line;
    int lineNum = 0;
    while (getline(file, line))
    {
        bool onlySpaces = true;
        for (int i = 0; i < (int)line.size(); i++)
        {
            if (!isspace((unsigned char)line[i]))
            {
                onlySpaces = false;
                break;
            }
        }
        if (onlySpaces)
        {
            continue;
        }

        lineNum++;
        cout << "\n[Line " << lineNum << "]";
        checkSentence(line);
    }

    file.close();
    return true;
}