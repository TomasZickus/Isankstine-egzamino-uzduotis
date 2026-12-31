# Išankstinė egzamino užduotis

## 1. Apie projektą

C++ programa, skirta tekstų analizei, žodžių pasikartojimų skaičiavimui, kryžminės nuorodų lentelės sudarymui ir URL adresų paieškai.

Projektą sudaro dvi atskiros programos:
- **Teksto analizė (`teksto_analize`)** – atlieka tekstų analizę ir išsaugo rezultatus.
- **Straipsnio importavimas (`straipsnio_importas`)** – atsisiunčia Lietuvos istorijos straipsnį iš lietuviškos Vikipedijos ir išsaugo jo tekstą faile `tekstas.txt`.

Projektas parašytas naudojant C++17 standartą, o kompiliavimui naudojamas CMake.

## 2. Funkcionalumas

**Žodžių pasikartojimų skaičiavimas**
- Suskaičiuojami skirtingų žodžių pasikartojimai, neatsižvelgiant į didžiąsias ir mažąsias raides.
- Rezultatai pateikiami terminale.
- Pasikartojantys žodžiai surikiuojami pagal dažnį ir išsaugomi faile `zodziu_dazniai.txt`.

**Kryžminė nuorodų lentelė**
- Nustatoma, kuriose pradinio teksto eilutėse yra kiekvienas pasikartojantis žodis.
- Rezultatai išsaugomi faile `cross_reference.txt`.

**URL adresų paieška**
- Ieškoma HTTP, HTTPS, `www` ir įprasto domeno formato adresų faile `tekstas_url.txt`.
- Domenų galūnės tikrinamos pagal `tld_list.txt` pateiktą TLD sąrašą.
- Aptikti adresai išsaugomi faile `url_adresai.txt`.

**Straipsnio importavimas**
- Automatiškai atsisiunčiamas lietuviškos Vikipedijos straipsnis „Lietuvos istorija“.
- Atrenkamas pagrindinis straipsnio tekstas, pašalinant nereikalingus puslapio elementus.
- Gautas tekstas išsaugomas faile `tekstas.txt`.

## 3. Naudojami failai

| Failas | Paskirtis |
|---|---|
| `CMakeLists.txt` | Projekto kompiliavimo konfigūracija. |
| `teksto_analize.cpp` | Teksto analizės programos išeities kodas. |
| `straipsnio_importas.cpp` | Straipsnio importavimo programos išeities kodas. |
| `tekstas.txt` | Tekstas žodžių analizei. |
| `tekstas_url.txt` | Tekstas URL adresų paieškai. |
| `tld_list.txt` | Galiojančių aukščiausio lygio domenų galūnių sąrašas. |
| `zodziu_dazniai.txt` | Žodžių pasikartojimų rezultatai. |
| `cross_reference.txt` | Kryžminė nuorodų lentelė. |
| `url_adresai.txt` | Aptikti URL adresai. |

TLD sąrašas paremtas oficialiu [IANA aukščiausio lygio domenų sąrašu](https://data.iana.org/TLD/tlds-alpha-by-domain.txt). Jis naudojamas patikrinti, ar aptikto domeno galūnė yra žinoma ir įtraukta į sąrašą.

## 4. Įdiegimas ir kompiliavimas

Reikalinga:
- C++17 palaikantis kompiliatorius.
- CMake (3.15 arba naujesnė versija).
- `libcurl` ir `libxml2` bibliotekos (reikalingos straipsnio importavimo programai).

Atsisiųskite repozitoriją:

```bash
git clone https://github.com/TomasZickus/Isankstine-egzamino-uzduotis.git
cd Isankstine-egzamino-uzduotis
```

Sukonfigūruokite ir sukompiliuokite projektą:

```bash
cmake -S . -B build
cmake --build build
```

Windows aplinkoje su MinGW galima naudoti:

```bash
cmake -G "MinGW Makefiles" -S . -B build
cmake --build build
```

## 5. Naudojimosi instrukcija ir rezultatai

Programos paleidžiamos atskirai:

1. **`straipsnio_importas`** – atsisiunčia straipsnį ir sukuria arba atnaujina `tekstas.txt` failą. Reikalingas interneto ryšys.
2. **`teksto_analize`** – analizuoja `tekstas.txt`, ieško URL adresų faile `tekstas_url.txt` ir naudoja `tld_list.txt` domenų galūnėms tikrinti.

Atlikus analizę, rezultatai pateikiami terminale ir išsaugomi atskiruose tekstiniuose failuose.

### Programos veikimas

<img width="722" height="125" alt="image" src="https://github.com/user-attachments/assets/b66d3bf5-1690-405f-8160-8d3b9b6212bc" />

*Straipsnio importavimo programos paleidimas MSYS2 UCRT64 terminale ir sėkmingas teksto išsaugojimas*

<img width="631" height="732" alt="image" src="https://github.com/user-attachments/assets/c4c3a55b-ab10-4ba0-9686-569962e67a7a" />

*Teksto analizės programos terminalo išvesties fragmentas su žodžių pasikartojimais*

<img width="1717" height="542" alt="image" src="https://github.com/user-attachments/assets/5dc34a21-dc25-4f76-be6b-c85f66b94682" />

*Sugeneruoti rezultatų failai: žodžių dažniai, kryžminė nuorodų lentelė ir URL adresai*

## 6. Releases

### v1.0 – Galutinė versija

- Įgyvendintas žodžių pasikartojimų skaičiavimas.
- Sudaryta kryžminė nuorodų lentelė.
- Realizuota URL adresų paieška naudojant TLD sąrašą.
- Sukurta automatinio straipsnio importavimo funkcija.
- Parengtas CMake konfigūracijos failas ir projekto dokumentacija.
