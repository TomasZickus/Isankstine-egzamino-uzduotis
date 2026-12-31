
#include <iostream>
#include <fstream>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <set>
#include <cctype>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

struct WordInfo {
    int count = 0;
    string displayForm;
};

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

    if ((c >= 0x00C0 && c <= 0x00D6) ||
        (c >= 0x00D8 && c <= 0x00DE)) {
        return c + 32;
    }

    // Lietuviskos didziosios raides.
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

map<string, WordInfo> countWords(const string& text) {
    map<string, WordInfo> wordCounts;
    string word;
    bool containsLetter = false;

    auto saveWord = [&]() {
        // Vien tik skaiciai (pvz., metai) nelaikomi zodziais.
        if (!word.empty() && containsLetter) {
            string key = normalizeWord(word);
            WordInfo& info = wordCounts[key];

            if (info.count == 0) {
                // Issaugoma pirmojo aptikto zodzio rasymo forma.
                info.displayForm = word;
            }

            ++info.count;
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

// 3 punktas: TLD (aukščiausio lygio domenų galūnių) sąrašo įkėlimas.
set<string> loadTLDs(const string& fileName) {
    set<string> tlds;
    ifstream input(fileName);

    if (!input) {
        cerr << "Nepavyko atidaryti TLD failo: "
             << fileName << '\n';
        return tlds;
    }

    string line;

    while (getline(input, line)) {
        // Praleidžiame informacines eilutes, prasidedančias #.
        if (line.empty() || line[0] == '#') {
            continue;
        }

        // Pašaliname Windows eilutės pabaigos simbolį.
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        // TLD galūnes saugome didžiosiomis raidėmis.
        transform(line.begin(), line.end(), line.begin(),
                  [](unsigned char c) {
                      return static_cast<char>(toupper(c));
                  });

        if (!line.empty()) {
            tlds.insert(line);
        }
    }

    return tlds;
}

// Patikrina, ar domeno vardas turi tinkamą struktūrą
// ir ar jo galūnė yra pateiktame TLD sąraše.
bool isValidDomain(const string& host, const set<string>& tlds) {
    if (host.empty()) {
        return false;
    }

    // Šioje programos versijoje nepalaikome prievadų
    // ir prisijungimo duomenų domeno dalyje.
    if (host.find(':') != string::npos ||
        host.find('@') != string::npos) {
        return false;
    }

    string domain = host;

    // Pašaliname galimą tašką domeno pabaigoje.
    if (!domain.empty() && domain.back() == '.') {
        domain.pop_back();
    }

    vector<string> labels;
    string label;
    stringstream ss(domain);

    while (getline(ss, label, '.')) {
        if (label.empty()) {
            return false;
        }

        // Domeno dalis negali prasidėti ar baigtis brūkšneliu.
        if (label.front() == '-' || label.back() == '-') {
            return false;
        }

        // Leidžiamos tik raidės, skaitmenys ir brūkšneliai.
        for (unsigned char c : label) {
            if (!isalnum(c) && c != '-') {
                return false;
            }
        }

        labels.push_back(label);
    }

    // Reikalaujame bent dviejų domeno dalių, pvz., vu.lt.
    if (labels.size() < 2) {
        return false;
    }

    string tld = labels.back();

    transform(tld.begin(), tld.end(), tld.begin(),
              [](unsigned char c) {
                  return static_cast<char>(toupper(c));
              });

    return tlds.find(tld) != tlds.end();
}

// Patikrina, ar tekstas nurodytoje pozicijoje prasideda
// konkrečiu prefiksu, neatsižvelgiant į raidžių dydį.
bool startsWithIgnoreCase(const string& text, size_t position,
                          const string& prefix) {
    if (position + prefix.size() > text.size()) {
        return false;
    }

    for (size_t i = 0; i < prefix.size(); ++i) {
        unsigned char a = static_cast<unsigned char>(text[position + i]);
        unsigned char b = static_cast<unsigned char>(prefix[i]);

        if (tolower(a) != tolower(b)) {
            return false;
        }
    }

    return true;
}

// Iš teksto išrenka URL adresus.
vector<string> extractURLs(const string& text, const set<string>& tlds) {
    vector<string> urls;
    size_t position = 0;

    while (position < text.size()) {
        // URL pradžios negali būti žodžio ar kito domeno viduryje.
        if (position > 0) {
            unsigned char previous =
                static_cast<unsigned char>(text[position - 1]);

            if (isalnum(previous) || previous == '-' || previous == '.') {
                ++position;
                continue;
            }
        }

        bool hasScheme =
            startsWithIgnoreCase(text, position, "https://") ||
            startsWithIgnoreCase(text, position, "http://");

        bool hasWWW = startsWithIgnoreCase(text, position, "www.");

        // Surandame galimą URL pradžią.
        bool possibleURL = hasScheme || hasWWW;

        // Be prefikso taip pat tikriname domenus, pvz., vu.lt.
        if (!possibleURL &&
            (isalpha(static_cast<unsigned char>(text[position])) ||
             isdigit(static_cast<unsigned char>(text[position])))) {
            possibleURL = true;
        }

        if (!possibleURL) {
            ++position;
            continue;
        }

        // Skaitome iki tarpo arba simbolio, kuris negali būti URL dalis.
        size_t end = position;

        while (end < text.size()) {
            unsigned char c = static_cast<unsigned char>(text[end]);

            if (isspace(c) || c == '<' || c == '>' ||
                c == '"' || c == '\'') {
                break;
            }

            ++end;
        }

        string candidate = text.substr(position, end - position);

        // Pašaliname skyrybos ženklus, kurie dažnai eina po URL sakinyje.
        while (!candidate.empty()) {
            char last = candidate.back();

            if (last == '.' || last == ',' || last == '!' ||
                last == '?' || last == ';' || last == ':' ||
                last == ')' || last == ']' || last == '}') {
                candidate.pop_back();
            }
            else {
                break;
            }
        }

        // Išskiriame domeno dalį.
        size_t hostStart = 0;

        if (startsWithIgnoreCase(candidate, 0, "https://")) {
            hostStart = 8;
        }
        else if (startsWithIgnoreCase(candidate, 0, "http://")) {
            hostStart = 7;
        }

        size_t hostEnd = candidate.find_first_of("/?#", hostStart);

        if (hostEnd == string::npos) {
            hostEnd = candidate.size();
        }

        string host = candidate.substr(hostStart, hostEnd - hostStart);

        // Jei domenas tinkamas, išsaugome visą URL.
        if (!candidate.empty() && isValidDomain(host, tlds)) {
            urls.push_back(candidate);
            position += candidate.size();
        }
        else {
            ++position;
        }
    }

    return urls;
}

int main() {
#ifdef _WIN32
    // Nustatome UTF-8 koduote, kad Windows terminale lietuviskos raides
    // butu atvaizduojamos teisingai.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    const string inputFileName = "tekstas.txt";
    const string outputFileName = "zodziu_dazniai.txt";
    const string crossReferenceFileName = "cross_reference.txt";

    ifstream input(inputFileName, ios::binary);

    if (!input) {
        cerr << "Nepavyko atidaryti failo: " << inputFileName << '\n';
        return 1;
    }

    string text((istreambuf_iterator<char>(input)),
                istreambuf_iterator<char>());
    input.close();

    if (text.empty()) {
        cerr << "Failas " << inputFileName << " yra tuščias.\n";
        return 1;
    }

    map<string, WordInfo> wordCounts = countWords(text);

    // Isvedame visus skirtingus zodzius i terminala abeceles tvarka.
    cout << "\nVISI SKIRTINGI ŽODŽIAI IR JŲ PASIKARTOJIMAI\n";
    cout << "Žodis | Kiekis\n";
    cout << "------------------------------\n";

    int repeatedWords = 0;

    for (const auto& entry : wordCounts) {
        cout << entry.second.displayForm << " | "
             << entry.second.count << '\n';

        if (entry.second.count > 1) {
            ++repeatedWords;
        }
    }

    // Pasikartojancius zodzius rikiuojame pagal dazni mazejimo tvarka.
    // Jei daznis vienodas, zodzius rikiuojame abeceles tvarka.
    vector<pair<string, WordInfo>> repeated;

    for (const auto& entry : wordCounts) {
        if (entry.second.count > 1) {
            repeated.push_back(entry);
        }
    }

    sort(repeated.begin(), repeated.end(),
         [](const auto& a, const auto& b) {
             if (a.second.count != b.second.count) {
                 return a.second.count > b.second.count;
             }
             return a.first < b.first;
         });

    // 1 punktas: pasikartojanciu zodziu dazniu failas.
    ofstream output(outputFileName, ios::binary);

    if (!output) {
        cerr << "Nepavyko sukurti failo: " << outputFileName << '\n';
        return 1;
    }

    output << "PASIKARTOJANTYS ŽODŽIAI (NUO DAŽNIAUSIO IKI REČIAUSIO)\n";
    output << "Žodis | Pasikartojimų skaičius\n";
    output << "--------------------------------\n";

    for (const auto& entry : repeated) {
        output << entry.second.displayForm << " | "
               << entry.second.count << '\n';
    }

    output.close();

    if (!output) {
        cerr << "Įvyko klaida įrašant rezultatus į failą "
             << outputFileName << ".\n";
        return 1;
    }

    // 2 punktas: kiekvieno pasikartojancio zodzio eiluciu numeriai.
    // Eilute laikoma fizine teksto eilute faile tekstas.txt.
    map<string, vector<int>> crossReference;
    ifstream lineInput(inputFileName, ios::binary);

    if (!lineInput) {
        cerr << "Nepavyko dar karta atidaryti failo: "
             << inputFileName << '\n';
        return 1;
    }

    string line;
    int lineNumber = 0;

    while (getline(lineInput, line)) {
        ++lineNumber;

        // Suskaiciuojame zodzius tik dabartineje eiluteje.
        // Map'e kiekvienas zodis yra tik viena karta, todel net jei
        // eiluteje zodis kartojasi kelis kartus, jos numeris bus irasytas
        // tik viena karta.
        map<string, WordInfo> lineWordCounts = countWords(line);

        for (const auto& entry : lineWordCounts) {
            crossReference[entry.first].push_back(lineNumber);
        }
    }

    lineInput.close();

    ofstream crossReferenceOutput(crossReferenceFileName, ios::binary);

    if (!crossReferenceOutput) {
        cerr << "Nepavyko sukurti failo: "
             << crossReferenceFileName << '\n';
        return 1;
    }

    crossReferenceOutput
        << "KRYŽMINĖ NUORODŲ LENTELĖ (PASIKARTOJANTYS ŽODŽIAI)\n";
    crossReferenceOutput << "Žodis | Pasikartojimų skaičius | Eilutės\n";
    crossReferenceOutput << "--------------------------------------------------\n";

    // Naudojame bendra zodziu dazniu lentele, kad i faila patektu
    // tik tie zodziai, kurie visame tekste pasikartojo daugiau nei karta.
    // crossReference yra map, todel zodziai pateikiami abeceles tvarka.
    for (const auto& entry : crossReference) {
        auto wordInfo = wordCounts.find(entry.first);

        if (wordInfo != wordCounts.end() && wordInfo->second.count > 1) {
            crossReferenceOutput << wordInfo->second.displayForm << " | "
                                 << wordInfo->second.count << " | ";

            for (size_t i = 0; i < entry.second.size(); ++i) {
                if (i > 0) {
                    crossReferenceOutput << ", ";
                }

                crossReferenceOutput << entry.second[i];
            }

            crossReferenceOutput << '\n';
        }
    }

    crossReferenceOutput.close();

    if (!crossReferenceOutput) {
        cerr << "Įvyko klaida įrašant rezultatus į failą "
             << crossReferenceFileName << ".\n";
        return 1;
    }

    // 3 punktas: URL adresu paieška tekste.

    const string urlInputFileName = "tekstas_url.txt";
    const string tldFileName = "tld_list.txt";
    const string urlOutputFileName = "url_adresai.txt";

    // Įkeliame galiojančių TLD galūnių sąrašą.
    set<string> tlds = loadTLDs(tldFileName);

    if (tlds.empty()) {
        cerr << "Nepavyko įkelti TLD sąrašo arba jis yra tuščias.\n";
        return 1;
    }

    // Nuskaitome tekstą, kuriame ieškosime URL adresų.
    ifstream urlInput(urlInputFileName, ios::binary);

    if (!urlInput) {
        cerr << "Nepavyko atidaryti failo: "
             << urlInputFileName << '\n';
        return 1;
    }

    string urlText((istreambuf_iterator<char>(urlInput)),
                   istreambuf_iterator<char>());

    urlInput.close();

    if (urlText.empty()) {
        cerr << "Failas " << urlInputFileName << " yra tuščias.\n";
        return 1;
    }

    // Atliekame URL paiešką.
    vector<string> urls = extractURLs(urlText, tlds);

    // Išsaugome rastus adresus atskirame faile.
    ofstream urlOutput(urlOutputFileName, ios::binary);

    if (!urlOutput) {
        cerr << "Nepavyko sukurti failo: "
             << urlOutputFileName << '\n';
        return 1;
    }

    for (const string& url : urls) {
        urlOutput << url << '\n';
    }

    urlOutput.close();

    if (!urlOutput) {
        cerr << "Įvyko klaida įrašant URL adresus į failą "
             << urlOutputFileName << ".\n";
        return 1;
    }

    cout << "\nURL adresų paieška baigta.\n";
    cout << "Aptikta URL adresų: " << urls.size() << '\n';
    cout << "URL adresų sąrašas išsaugotas faile: "
         << urlOutputFileName << '\n';

    cout << "\nŽodžių analizė baigta.\n";
    cout << "Iš viso skirtingų žodžių: " << wordCounts.size() << '\n';
    cout << "Daugiau nei vieną kartą pasikartojančių žodžių: "
         << repeatedWords << '\n';
    cout << "Pasikartojančių žodžių sąrašas išsaugotas faile: "
         << outputFileName << '\n';
    cout << "Kryžminė nuorodų lentelė išsaugota faile: "
         << crossReferenceFileName << '\n';

    return 0;
}
