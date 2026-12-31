# Išankstinė egzamino užduotis

## 1. Apie projektą

Šis projektas yra skirtas tekstų analizei ir darbui su asociatyviaisiais konteineriais bei `std::string` biblioteka C++ programavimo kalboje.

Projektą sudaro dvi atskiros programos:

- **Teksto analizės programa** – analizuoja tekstinius duomenis, skaičiuoja žodžių pasikartojimus, sudaro kryžminę nuorodų lentelę ir ieško tekste esančių URL adresų.
- **Straipsnio importavimo programa** – atsisiunčia straipsnį iš lietuviškos Vikipedijos, atrenka pagrindinį jo turinį ir išsaugo jį tekstiniame faile, kurį galima naudoti tolesnei analizei.

Abi programos parašytos C++ kalba, naudojant C++17 standartą. Jų kompiliavimui ir projektui konfigūruoti naudojamas CMake.

## 2. Funkcionalumas

### 2.1. Žodžių pasikartojimų skaičiavimas

Programa nuskaito failo `tekstas.txt` turinį ir suskaičiuoja, kiek kartų tekste pasikartoja kiekvienas skirtingas žodis.

Atliekant analizę:
- Skyrybos ženklai ir tarpai naudojami žodžiams atskirti.
- Žodžių palyginimas atliekamas neatsižvelgiant į didžiąsias ir mažąsias raides.
- Išsaugoma pirmą kartą aptikto žodžio rašymo forma.
- Žodžiai, sudaryti vien tik iš skaitmenų, nelaikomi žodžiais.
- Visi skirtingi žodžiai ir jų pasikartojimų skaičiai pateikiami terminale.

Atskirame faile `zodziu_dazniai.txt` išsaugomi tik tie žodžiai, kurie tekste pasikartojo daugiau nei vieną kartą. Jie surikiuojami pagal pasikartojimų skaičių mažėjimo tvarka. Jeigu kelių žodžių pasikartojimų skaičius vienodas, jie surikiuojami abėcėlės tvarka.

### 2.2. Kryžminė nuorodų lentelė

Programa sudaro kryžminę nuorodų lentelę, kurioje nurodoma, kuriose pradinio teksto eilutėse yra aptinkami pasikartojantys žodžiai.

Kiekvienam žodžiui pateikiama:
- Žodžio forma.
- Bendras pasikartojimų skaičius visame tekste.
- Eilučių, kuriose šis žodis aptinkamas, numeriai.

Eilutės numeruojamos pagal fizines failo `tekstas.txt` eilutes, pradedant nuo pirmosios. Jeigu tas pats žodis vienoje eilutėje pasikartoja kelis kartus, tos eilutės numeris lentelėje pateikiamas tik vieną kartą.

Rezultatai išsaugomi faile `cross-reference.txt`. Jame pateikiami tik tie žodžiai, kurie visame tekste pasikartojo daugiau nei vieną kartą.

### 2.3. URL adresų paieška

Programa taip pat ieško tekstuose esančių interneto adresų. Šiai funkcijai naudojamas atskiras failas `tekstas_url.txt`.

Atpažįstami keli URL pateikimo formatai:

- Adresai su HTTPS protokolu, pavyzdžiui, `https://www.example.com`.
- Adresai su HTTP protokolu, pavyzdžiui, `http://example.org/page`.
- Adresai su `www` prefiksu, pavyzdžiui, `www.wikipedia.org`.
- Domenų adresai be protokolo ir `www` prefikso, pavyzdžiui, `vu.lt` arba `example.com`.

URL tikrinimui naudojamas faile `tld_list.txt` pateiktas aukščiausio lygio domenų (TLD) galūnių sąrašas. Programa patikrina, ar aptikto domeno galūnė yra šiame sąraše, taip pat ar domeno dalys atitinka nustatytas struktūros taisykles.

Papildomai:
- Pašalinami po URL adreso sakinyje esantys skyrybos ženklai.
- Išsaugomas visas aptiktas adresas, įskaitant jo kelią ir parametrus, jeigu jie yra.
- Atpažinti adresai išsaugomi atskirame faile `url_adresai.txt`.
- Terminale pateikiamas aptiktų URL adresų skaičius.

Šioje programos versijoje domenų dalyse nepalaikomi prievadai ir prisijungimo duomenys. Domeno dalių simboliams leidžiamos raidės, skaitmenys ir brūkšneliai, o domeno galūnė turi būti pateiktame TLD sąraše.

### 2.4. Straipsnio importavimas

Atskira programa `straipsnio_importas` automatiškai atsisiunčia lietuviškos Vikipedijos straipsnį **„Lietuvos istorija“**.

Straipsnio HTML turiniui atsisiųsti naudojama `libcurl` biblioteka, o HTML dokumentui analizuoti ir reikalingiems elementams atrinkti – `libxml2` biblioteka.

Importavimo metu:
- Atsisiunčiamas straipsnio HTML turinys.
- Surandama pagrindinė straipsnio turinio dalis.
- Pašalinami nereikalingi HTML elementai, tokie kaip lentelės, paveikslėlių blokai, navigacijos elementai, išnašos ir kitas papildomas turinys.
- Atrenkamos straipsnio antraštės, pastraipos ir paprasti sąrašų punktai.
- Praleidžiami tokie papildomi skyriai kaip šaltiniai, nuorodos, literatūra ir išnašos.
- Pašalinamos tam tikros redakcinės pastabos ir sutvarkomi tarpai bei eilučių skirtukai.

Galiausiai atrinktas tekstas išsaugomas faile `tekstas.txt`. Šis failas gali būti naudojamas kaip pradiniai duomenys teksto analizės programai.

## 3. Programos veikimo principas

Projektą sudaro dvi nepriklausomai paleidžiamos programos, todėl jų veikimas aprašomas atskirai.

### 3.1. Teksto analizės programos veikimas

Paleidus `teksto_analize` programą, automatiškai atliekami šie veiksmai:

1. Nuskaitomas failas `tekstas.txt`.
2. Tekstas apdorojamas ir suskaičiuojami visų skirtingų žodžių pasikartojimai.
3. Terminale pateikiamas visų skirtingų žodžių sąrašas ir jų pasikartojimų skaičiai.
4. Išrenkami pasikartojantys žodžiai ir jų rezultatai išsaugomi faile `zodziu_dazniai.txt`.
5. Pradinis tekstas dar kartą nuskaitomas eilutėmis, nustatant, kuriose eilutėse yra kiekvienas žodis.
6. Sudaroma kryžminė nuorodų lentelė ir ji išsaugoma faile `cross-reference.txt`.
7. Įkeliamas TLD galūnių sąrašas iš `tld_list.txt`.
8. Nuskaitomas failas `tekstas_url.txt` ir jame atliekama URL adresų paieška.
9. Aptikti URL adresai išsaugomi faile `url_adresai.txt`.
10. Terminale pateikiama informacija apie analizės rezultatus ir sukurtus failus.

Žodžių skaičiavimui naudojamas `std::map`, kuriame žodžiai saugomi kaip raktai, o jų informacija – kaip reikšmės. Žodžio informacija apima pasikartojimų skaičių ir pirmą kartą aptiktą jo rašymo formą.

Kryžminės nuorodų lentelės sudarymui taip pat naudojamas `std::map`, kuriame kiekvienam žodžiui priskiriamas eilučių numerių `std::vector`.

Pasikartojantys žodžiai papildomai perkeliami į `std::vector` ir surikiuojami naudojant `std::sort`.

URL paieškai naudojamas `std::set`, kuriame saugomos galiojančios TLD galūnės, bei `std::vector`, kuriame kaupiami aptikti adresai.

Lietuviškų ir kitų naudojamų lotyniškų raidžių apdorojimui realizuotas UTF-8 simbolių nuskaitymas ir mažųjų raidžių normalizavimas. Windows aplinkoje taip pat nustatoma UTF-8 konsolės koduotė, kad lietuviški simboliai terminale būtų atvaizduojami tinkamai.

### 3.2. Straipsnio importavimo programos veikimas

Paleidus `straipsnio_importas` programą, automatiškai atliekami šie veiksmai:

1. Inicijuojamos `libcurl` ir `libxml2` bibliotekos.
2. Atsisiunčiamas Lietuvos istorijos straipsnio HTML turinys iš lietuviškos Vikipedijos.
3. HTML turinys išanalizuojamas, o pagal HTML struktūrą surandamas pagrindinis straipsnio blokas.
4. Pašalinami nereikalingi elementai ir atrenkamas pagrindinis straipsnio tekstas.
5. Sutvarkomas atrinkto teksto formatavimas.
6. Sukuriamas arba perrašomas failas `tekstas.txt`, į kurį įrašomas straipsnio turinys.

Jeigu atsisiuntimo, HTML analizavimo ar failo sukūrimo metu įvyksta klaida, programa pateikia atitinkamą pranešimą ir nutraukia vykdymą.

## 4. Naudojami failai

Projekte naudojami šie failai:

| Failas | Paskirtis |
|---|---|
| `CMakeLists.txt` | CMake konfigūracijos failas, aprašantis abiejų programų kompiliavimą ir reikalingų bibliotekų prijungimą. |
| `teksto_analize.cpp` | Pagrindinis teksto analizės programos C++ išeities kodo failas. |
| `straipsnio_importas.cpp` | Straipsnio importavimo programos C++ išeities kodo failas. |
| `tekstas.txt` | Pradinis tekstas žodžių analizei. Jį taip pat gali sukurti straipsnio importavimo programa. |
| `tekstas_url.txt` | Atskiras tekstas, kuriame atliekama URL adresų paieška. |
| `tld_list.txt` | Aukščiausio lygio domenų galūnių sąrašas, naudojamas URL adresų tikrinimui. |
| `zodziu_dazniai.txt` | Automatiškai sukuriamas failas, kuriame pateikiami pasikartojantys žodžiai ir jų dažniai. |
| `cross-reference.txt` | Automatiškai sukuriamas failas su pasikartojančių žodžių eilučių numeriais. |
| `url_adresai.txt` | Automatiškai sukuriamas failas su aptiktais URL adresais. |
| `README.md` | Projekto aprašymas, kompiliavimo ir naudojimosi instrukcijos. |

**Svarbu:** trys rezultatų failai (`zodziu_dazniai.txt`, `cross-reference.txt` ir `url_adresai.txt`) sukuriami automatiškai, todėl prieš paleidžiant programą jų turėti nebūtina. Jeigu jie jau egzistuoja, nauji rezultatai įrašomi vietoje ankstesnio turinio.

Teksto analizės programai reikalingi `tekstas.txt`, `tekstas_url.txt` ir `tld_list.txt` failai. Juos reikia laikyti programai pasiekiamame darbiniame kataloge.

## 5. Įdiegimas ir kompiliavimas

### 5.1. Reikalavimai

Norint sukompiliuoti projektą, reikalinga:

- C++17 standartą palaikanti C++ kompiliatoriaus versija.
- CMake (ne senesnė nei 3.15 versija).
- `libcurl` biblioteka.
- `libxml2` biblioteka.

`libcurl` ir `libxml2` reikalingos tik straipsnio importavimo programai. Teksto analizės programa naudoja standartines C++ bibliotekas.

### 5.2. Projekto atsisiuntimas

Atsisiųskite repozitoriją iš GitHub:

```bash
git clone https://github.com/TomasZickus/Isankstine-egzamino-uzduotis.git
```

Pereikite į projekto katalogą:

```bash
cd Isankstine-egzamino-uzduotis
```

### 5.3. Projekto konfigūravimas ir kompiliavimas

Projekto šakniniame kataloge vykdykite šias komandas:

```bash
cmake -S . -B build
cmake --build build
```

Pirmoji komanda sukonfigūruoja projektą ir sukuria `build` katalogą, o antroji sukompiliuoja abi programas.

Jeigu naudojama Windows aplinka su MinGW kompiliatoriumi, galima nurodyti generatorių:

```bash
cmake -G "MinGW Makefiles" -S . -B build
cmake --build build
```

Prieš konfigūruojant projektą būtina įsitikinti, kad CMake gali rasti `libcurl` ir `libxml2` bibliotekas. Jeigu jos nėra įdiegtos arba jų vieta nėra nurodyta CMake aplinkoje, straipsnio importavimo programos konfigūravimas gali nepavykti.

Sėkmingai sukompiliavus projektą, sukuriamos dvi vykdomosios programos: `teksto_analize` ir `straipsnio_importas` (Windows aplinkoje – su `.exe` plėtiniu).

## 6. Naudojimosi instrukcija

Abi programos paleidžiamos atskirai. Jos neturi bendro meniu, todėl reikia pasirinkti, kurią funkciją norima atlikti.

### 6.1. Straipsnio importavimas

Paleiskite `straipsnio_importas` programą.

Ji automatiškai prisijungs prie lietuviškos Vikipedijos, atsisiųs straipsnį „Lietuvos istorija“, apdoros jo turinį ir sukurs arba atnaujins `tekstas.txt` failą.

Šiai funkcijai reikalingas interneto ryšys.

### 6.2. Teksto analizė

Prieš paleisdami `teksto_analize` programą įsitikinkite, kad darbiniame kataloge yra šie failai:

- `tekstas.txt`
- `tekstas_url.txt`
- `tld_list.txt`

Paleidus programą, teksto analizė ir URL adresų paieška atliekamos automatiškai.

Baigus darbą:
- Terminale matysite skirtingų žodžių sąrašą ir jų pasikartojimų skaičius.
- Faile `zodziu_dazniai.txt` rasite pasikartojančių žodžių sąrašą.
- Faile `cross-reference.txt` rasite pasikartojančių žodžių eilučių numerius.
- Faile `url_adresai.txt` rasite aptiktus URL adresus.

Jeigu norite analizuoti kitą tekstą, galite pakeisti `tekstas.txt` turinį. Jeigu norite atlikti URL paiešką kitame tekste, pakeiskite `tekstas_url.txt` turinį. Programos automatiškai apdoros atnaujintus failus kito paleidimo metu.

## 7. Rezultatai

Įgyvendinus užduotį sukurtos dvi C++ programos, leidžiančios automatizuoti tekstinio turinio paruošimą ir analizę.

Teksto analizės programa:
- Suskaičiuoja skirtingų žodžių pasikartojimus.
- Atrenka ir surikiuoja pasikartojančius žodžius.
- Sudaro kryžminę nuorodų lentelę su teksto eilučių numeriais.
- Atpažįsta skirtingais formatais pateiktus URL adresus, tikrindama jų domenų galūnes pagal TLD sąrašą.
- Išsaugo rezultatus atskiruose tekstiniuose failuose.

Straipsnio importavimo programa leidžia automatiškai gauti tekstinį straipsnio variantą, pašalinant didelę dalį su pagrindiniu turiniu nesusijusių HTML elementų. Taip paruoštą tekstą galima naudoti žodžių analizei.

Projektas taip pat leidžia atskirai keisti analizuojamus tekstus, nekeičiant programos išeities kodo.

## 8. Releases

### v1.0 – Galutinė versija

Pirmoji galutinė išankstinės egzamino užduoties versija.

Įgyvendinta:
- Žodžių pasikartojimų skaičiavimo funkcija.
- Pasikartojančių žodžių išsaugojimas ir rikiavimas pagal dažnį.
- Kryžminės nuorodų lentelės sudarymas.
- URL adresų paieška naudojant TLD galūnių sąrašą.
- Automatinis Lietuvos istorijos straipsnio atsisiuntimas ir teksto išsaugojimas.
- CMake konfigūracijos failas abiejų programų kompiliavimui.
- Projekto aprašymas ir naudojimosi instrukcijos.
