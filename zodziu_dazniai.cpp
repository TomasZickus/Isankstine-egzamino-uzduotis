#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <cstdint>

using namespace std;

// Nuskaito viena UTF-8 simboli ir grazina jo Unicode koda.
uint32_t readCodePoint(const string& text, size_t& position) {
    unsigned char first = static_cast<unsigned char>(text[position++]);

    if (first < 0x80) return first;

    int extraBytes = 0;
    uint32_t codePoint = 0;

    if ((first & 0xE0) == 0xC0) {
        extraBytes = 1;
        codePoint = first & 0x1F;
    }
    else if ((first & 0xF0) == 0xE0) {
        extraBytes = 2;
        codePoint = first & 0x0F;
    }
    else if ((first & 0xF8) == 0xF0) {
        extraBytes = 3;
        codePoint = first & 0x07;
    }
    else {
        return first;
    }

    for (int i = 0; i < extraBytes && position < text.size(); ++i) {
        unsigned char next = static_cast<unsigned char>(text[position]);
        if ((next & 0xC0) != 0x80) break;
        ++position;
        codePoint = (codePoint << 6) | (next & 0x3F);
    }

    return codePoint;
}

void appendCodePoint(string& text, uint32_t codePoint) {
    if (codePoint <= 0x7F) {
        text += static_cast<char>(codePoint);
    }
    else if (codePoint <= 0x7FF) {
        text += static_cast<char>(0xC0 | (codePoint >> 6));
        text += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
    else if (codePoint <= 0xFFFF) {
        text += static_cast<char>(0xE0 | (codePoint >> 12));
        text += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        text += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
    else {
        text += static_cast<char>(0xF0 | (codePoint >> 18));
        text += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
        text += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        text += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

bool isLetter(uint32_t c) {
    // Lotyniskos raides, iskaitant lietuviskas raides su diakritiniais zenklais.
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= 0x00C0 && c <= 0x02AF) ||
           (c >= 0x1E00 && c <= 0x1EFF);
}

bool isDigit(uint32_t c) {
    return c >= '0' && c <= '9';
}

uint32_t toLower(uint32_t c) {
    if (c >= 'A' && c <= 'Z') return c + 32;

    // Lotyniskos-1 didziosios raides.
    if ((c >= 0x00C0 && c <= 0x00D6) ||
        (c >= 0x00D8 && c <= 0x00DE)) {
        return c + 32;
    }

    // Lietuviskos didziosios raides, kuriu atitikmenys nera
    // pilnai padengiami vien ASCII konvertavimu.
    switch (c) {
        case 0x0104: return 0x0105; // Ą -> ą
        case 0x010C: return 0x010D; // Č -> č
        case 0x0118: return 0x0119; // Ę -> ę
        case 0x0116: return 0x0117; // Ė -> ė
        case 0x012E: return 0x012F; // Į -> į
        case 0x0160: return 0x0161; // Š -> š
        case 0x0172: return 0x0173; // Ų -> ų
        case 0x016A: return 0x016B; // Ū -> ū
        case 0x017D: return 0x017E; // Ž -> ž
        default: return c;
    }
}

string normalizeWord(const string& word) {
    string result;
    size_t position = 0;

    while (position < word.size()) {
        uint32_t c = readCodePoint(word, position);
        appendCodePoint(result, toLower(c));
    }

    return result;
}

map<string, int> countWords(const string& text) {
    map<string, int> wordCounts;
    string word;
    bool containsLetter = false;

    auto saveWord = [&]() {
        // Vien tik skaiciai (pvz., metai) nelaikomi zodziais.
        if (!word.empty() && containsLetter) {
            ++wordCounts[normalizeWord(word)];
        }
        word.clear();
        containsLetter = false;
    };

    size_t position = 0;

    while (position < text.size()) {
        uint32_t c = readCodePoint(text, position);

        if (isLetter(c) || isDigit(c)) {
            appendCodePoint(word, c);
            if (isLetter(c)) containsLetter = true;
        }
        else {
            // Skyrybos zenklai ir tarpai atskiria zodzius.
            saveWord();
        }
    }

    saveWord();
    return wordCounts;
}

int main() {
    const string inputFileName = "tekstas.txt";
    const string outputFileName = "zodziu_dazniai.txt";

    ifstream input(inputFileName, ios::binary);

    if (!input) {
        cerr << "Nepavyko atidaryti failo: " << inputFileName << '\n';
        return 1;
    }

    string text((istreambuf_iterator<char>(input)),
                istreambuf_iterator<char>());
    input.close();

    if (text.empty()) {
        cerr << "Failas " << inputFileName << " yra tuscias.\n";
        return 1;
    }

    map<string, int> wordCounts = countWords(text);

    ofstream output(outputFileName, ios::binary);

    if (!output) {
        cerr << "Nepavyko sukurti failo: " << outputFileName << '\n';
        return 1;
    }

    output << "PASIKARTOJANCIU ZODZIU DAZNIAI\n";
    output << "Zodis | Pasikartojimu skaicius\n";
    output << "-----------------------------\n";

    int repeatedWords = 0;

    for (const auto& entry : wordCounts) {
        if (entry.second > 1) {
            output << entry.first << " | " << entry.second << '\n';
            ++repeatedWords;
        }
    }

    output.close();

    if (!output) {
        cerr << "Ivyko klaida irasant rezultatus.\n";
        return 1;
    }

    cout << "Zodziu analize baigta.\n";
    cout << "Is viso skirtingu zodziu: " << wordCounts.size() << '\n';
    cout << "Daugiau nei viena karta pasikartojanciu zodziu: "
         << repeatedWords << '\n';
    cout << "Rezultatai issaugoti faile: " << outputFileName << '\n';

    return 0;
}
