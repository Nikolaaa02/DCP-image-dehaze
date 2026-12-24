# DCP - Virtuelna platforma

## Uputstvo za izgradnju i pokretanje na Linux sistemu

## 1. Zavisnosti.

Za izgradnju i pokretanje projekta potrebno je:
- C++ kompajler sa podrškom za C++17
- CMake verzije 3.16 ili novije
- OpenCV 4.x
- SystemC 3.x

## 2. Izgradnja i pokretanje na Linux sistemu.

1. Instalacija potrebnih paketa:
```
sudo apt update
sudo apt install cmake g++ libopencv-dev
```
Pored navedenih paketa, potrebno je prethodno instalirati SystemC biblioteku.

2. Prelazak u direktorijum u kojem se nalazi projekat:
```
cd /home/admin/Desktop/y25-g11-esl./y25-g11/vp
```
Treba koristiti odgovarajuću putanju do foldera u kojem se nalazi virtuelna platforma

3. Konfiguracija projekta:
```
cmake -S . -B build -DSystemCLanguage_DIR="$HOME/systemc-3.0.2/lib/cmake/SystemCLanguage"
```
Putanja prosleđena kroz SystemCLanguage_DIR treba da odgovara lokaciji instalirane SystemC biblioteke. U primeru je korišćena instalacija SystemC 3.0.2.

4. Kompajliranje projekta:
```
cmake --build build
```
5. Pokretanje virtuelne platforme:
```
./build/VirtualPlatform ../spec/data/train.bmp output.png
```
Programu se prosleđuju dva argumenta komandne linije:
- Prvi argument predstavlja putanju do ulazne slike.
- Drugi argument predstavlja putanju i naziv izlazne slike.

Putanje do slika tumače se u odnosu na trenutni radni direktorijum iz kojeg je program pokrenut.