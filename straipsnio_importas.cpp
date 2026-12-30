
#include <iostream>
#include <fstream>
#include <string>
#include <set>
#include <vector>
#include <cctype>
#include <regex>

#include <curl/curl.h>
#include <libxml/HTMLparser.h>
#include <libxml/xpath.h>

using namespace std;

// ==========================================
// 1. HTML ATSISIUNTIMAS
// ==========================================

size_t WriteCallback(char* data, size_t size,
                     size_t count, void* userData) {
    size_t total = size * count;

    string* html = static_cast<string*>(userData);
    html->append(data, total);

    return total;
}

bool downloadHTML(const string& url, string& html) {
    CURL* curl = curl_easy_init();

    if (!curl) {
        cerr << "Nepavyko inicijuoti libcurl.\n";
        return false;
    }

    char errorBuffer[CURL_ERROR_SIZE] = {};

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &html);

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);

    curl_easy_setopt(curl, CURLOPT_USERAGENT,
                     "CplusplusArticleImporter/1.0");

    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errorBuffer);

    CURLcode result = curl_easy_perform(curl);

    long statusCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &statusCode);

    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        cerr << "Nepavyko atsisiusti puslapio: "
             << (errorBuffer[0] ? errorBuffer :
                 curl_easy_strerror(result)) << "\n";
        return false;
    }

    if (statusCode != 200) {
        cerr << "Serveris grazino HTTP koda: "
             << statusCode << "\n";
        return false;
    }

    return true;
}

// ==========================================
// 2. TEKSTO TVARKYMAS
// ==========================================

string normalizeText(const string& input) {
    string text = input;

    // Nedalomus tarpus pakeiciame paprastais tarpais.
    size_t position = 0;

    while ((position = text.find("\xC2\xA0", position))
           != string::npos) {
        text.replace(position, 2, " ");
        ++position;
    }

    position = 0;

    while ((position = text.find("\xE2\x80\xAF", position))
           != string::npos) {
        text.replace(position, 3, " ");
        ++position;
    }

    // Sutvarkome tarpus ir eiluciu skirtukus.
    string result;
    bool previousSpace = true;

    for (unsigned char c : text) {
        if (isspace(c)) {
            if (!previousSpace) {
                result += ' ';
            }

            previousSpace = true;
        }
        else {
            result += static_cast<char>(c);
            previousSpace = false;
        }
    }

    if (!result.empty() && result.back() == ' ') {
        result.pop_back();
    }

    return result;
}

void replaceAll(string& text, const string& from,
                const string& to) {
    if (from.empty()) return;

    size_t position = 0;

    while ((position = text.find(from, position))
           != string::npos) {
        text.replace(position, from.length(), to);
        position += to.length();
    }
}

string cleanText(const string& input) {
    string text = input;

    // Pasaliname Wikipedia redakcines pastabas.
    const vector<string> unwantedTags = {
        "[reikalingas šaltinis]",
        "[paaiškinti!]",
        "[paaiškinti]",
        "[patikslinti]",
        "[citation needed]"
    };

    for (const string& tag : unwantedTags) {
        replaceAll(text, tag, " ");
    }

    return normalizeText(text);
}

string getNodeText(xmlNode* node) {
    xmlChar* content = xmlNodeGetContent(node);

    if (!content) {
        return "";
    }

    string result =
        reinterpret_cast<const char*>(content);

    xmlFree(content);

    return cleanText(result);
}

// ==========================================
// 3. HTML PAGALBINES FUNKCIJOS
// ==========================================

void removeByXPath(xmlDoc* doc, xmlNode* article,
                   const string& expression) {
    xmlXPathContext* context = xmlXPathNewContext(doc);

    if (!context) return;

    xmlXPathSetContextNode(article, context);

    xmlXPathObject* result =
        xmlXPathEvalExpression(
            BAD_CAST expression.c_str(), context
        );

    if (result && result->nodesetval) {
        // Saliname nuo galo, kad nesugadintume
        // dar neapdorotu elementu nuorodu.
        for (int i = result->nodesetval->nodeNr - 1;
             i >= 0; --i) {

            xmlNode* node = result->nodesetval->nodeTab[i];

            xmlUnlinkNode(node);
            xmlFreeNode(node);
        }
    }

    if (result) {
        xmlXPathFreeObject(result);
    }

    xmlXPathFreeContext(context);
}

xmlNode* findArticle(xmlDoc* doc) {
    xmlXPathContext* context = xmlXPathNewContext(doc);

    if (!context) return nullptr;

    xmlXPathObject* result =
        xmlXPathEvalExpression(
            BAD_CAST
            "//div[contains(concat(' ', normalize-space(@class), ' '), ' mw-parser-output ')]",
            context
        );

    xmlNode* article = nullptr;

    if (result && result->nodesetval &&
        result->nodesetval->nodeNr > 0) {

        article = result->nodesetval->nodeTab[0];
    }

    if (result) xmlXPathFreeObject(result);

    xmlXPathFreeContext(context);

    return article;
}

// ==========================================
// 4. STRAIPSNIO TURINIO ATRINKIMAS
// ==========================================

struct ArticleBlock {
    string text;
    string tag;
};

bool isHeading(const string& tag) {
    return tag.size() == 2 &&
           tag[0] == 'h' &&
           tag[1] >= '1' &&
           tag[1] <= '6';
}

int headingLevel(const string& tag) {
    if (!isHeading(tag)) return 0;

    return tag[1] - '0';
}

bool isExcludedHeading(const string& text) {
    // Skyriai, kuriu turinys nera pagrindinis straipsnio tekstas.
    const set<string> excluded = {
        "Šaltiniai",
        "Nuorodos",
        "Išorinės nuorodos",
        "Literatūra",
        "Išnašos",
        "Pastabos",
        "Bibliografija",
        "Taip pat skaitykite",
        "Taip pat žiūrėkite",
        "Susiję straipsniai"
    };

    return excluded.count(text) > 0;
}

bool isYearRange(const string& text) {
    // Atmetami pavieniai laiko juostos intervalai,
    // pvz. 1230–1240 m.
    static const regex pattern(
        R"(^[0-9]{3,4}\s*[–-]\s*[0-9]{3,4}\s*m\.?$)"
    );

    return regex_match(text, pattern);
}

vector<ArticleBlock> collectArticleBlocks(
    xmlDoc* doc, xmlNode* article) {

    vector<ArticleBlock> blocks;

    // Pasaliname nereikalingus HTML elementus.
    removeByXPath(doc, article,
        ".//script | .//style | .//noscript"
        " | .//figure | .//table"
        " | .//sup[contains(concat(' ', normalize-space(@class), ' '), ' reference ')]"
        " | .//span[contains(concat(' ', normalize-space(@class), ' '), ' mw-editsection ')]"
        " | .//ol[contains(concat(' ', normalize-space(@class), ' '), ' references ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' reflist ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' mw-references-wrap ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' navbox ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' infobox ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' metadata ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' thumb ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' gallery ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' hatnote ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' portal ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' sistersitebox ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' toc ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' catlinks ')]"
        " | .//div[contains(concat(' ', normalize-space(@class), ' '), ' printfooter ')]"
    );

    xmlXPathContext* context = xmlXPathNewContext(doc);

    if (!context) return blocks;

    xmlXPathSetContextNode(article, context);

    // Atrenkame tik antrastes, pastraipas ir paprastus sarasus.
    const char* expression =
        ".//h2 | .//h3 | .//h4 | .//h5 | .//h6"
        " | .//p"
        " | .//li[not(ancestor::li) and not(.//p)]";

    xmlXPathObject* result =
        xmlXPathEvalExpression(
            BAD_CAST expression, context
        );

    if (result && result->nodesetval) {
        int skippedSectionLevel = 0;

        for (int i = 0;
             i < result->nodesetval->nodeNr; ++i) {

            xmlNode* node = result->nodesetval->nodeTab[i];

            string tag =
                reinterpret_cast<const char*>(node->name);

            bool heading = isHeading(tag);
            int level = headingLevel(tag);

            string text = getNodeText(node);

            if (text.empty()) continue;

            // Jeigu buvome nepageidaujamame skyriuje,
            // tikriname, ar prasideda naujas lygiavertis
            // arba aukstesnio lygio skyrius.
            if (skippedSectionLevel > 0) {
                if (heading && level <= skippedSectionLevel) {
                    if (isExcludedHeading(text)) {
                        skippedSectionLevel = level;
                        continue;
                    }

                    skippedSectionLevel = 0;
                }
                else {
                    continue;
                }
            }

            // Praleidziame visa nepageidaujama skyriu.
            if (heading && isExcludedHeading(text)) {
                skippedSectionLevel = level;
                continue;
            }

            // Praleidziame pavienius metu intervalus.
            if (isYearRange(text)) {
                continue;
            }

            blocks.push_back({text, tag});
        }
    }

    if (result) xmlXPathFreeObject(result);

    xmlXPathFreeContext(context);

    return blocks;
}

void extractArticle(const vector<ArticleBlock>& blocks,
                    ofstream& output) {

    for (const ArticleBlock& block : blocks) {
        if (block.tag == "li") {
            output << "- ";
        }

        output << block.text << "\n\n";
    }
}

// ==========================================
// 5. PAGRINDINE FUNKCIJA
// ==========================================

int main() {
    const string URL =
        "https://lt.wikipedia.org/w/index.php?title=Lietuvos_istorija&action=render";

    cout << "Atsisiunciamas Wikipedia straipsnis...\n";

    if (curl_global_init(CURL_GLOBAL_DEFAULT) != CURLE_OK) {
        cerr << "Nepavyko inicijuoti libcurl.\n";
        return 1;
    }

    xmlInitParser();

    string html;

    if (!downloadHTML(URL, html)) {
        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    cout << "HTML sekmingai atsisiustas.\n";

    // HTML analizavimas.
    xmlDoc* doc = htmlReadMemory(
        html.c_str(),
        static_cast<int>(html.size()),
        URL.c_str(),
        "UTF-8",
        HTML_PARSE_RECOVER |
        HTML_PARSE_NOERROR |
        HTML_PARSE_NOWARNING |
        HTML_PARSE_NONET
    );

    if (!doc) {
        cerr << "Nepavyko isanalizuoti HTML.\n";

        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    xmlNode* article = findArticle(doc);

    if (!article) {
        cerr << "Nepavyko rasti straipsnio turinio.\n";

        xmlFreeDoc(doc);
        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    // Atrenkame straipsnio turini.
    vector<ArticleBlock> blocks =
        collectArticleBlocks(doc, article);

    if (blocks.empty()) {
        cerr << "Nepavyko isgauti straipsnio teksto.\n";

        xmlFreeDoc(doc);
        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    // Sukuriame teksto faila.
    ofstream output("tekstas.txt", ios::binary);

    if (!output) {
        cerr << "Nepavyko sukurti tekstas.txt failo.\n";

        xmlFreeDoc(doc);
        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    output << "LIETUVOS ISTORIJA\n\n";

    extractArticle(blocks, output);

    output.close();

    if (!output) {
        cerr << "Ivyko klaida irasant faila.\n";

        xmlFreeDoc(doc);
        curl_global_cleanup();
        xmlCleanupParser();
        return 1;
    }

    cout << "\nStraipsnis sekmingai issaugotas!\n";
    cout << "Failas: tekstas.txt\n";

    xmlFreeDoc(doc);
    curl_global_cleanup();
    xmlCleanupParser();

    return 0;
}
