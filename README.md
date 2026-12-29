# TECTON – Kinetic Resonance Instrument

Virtuelni instrument sa šest fizičkih modela (IMPACT, SPRING, FRICTION, RESONATOR, MEMBRANE, MOTION), simulacijom tektonskog rasjeda, matricom interakcija, 16 glasova, MPE podrškom, sekvencerom i 225 preseta. Bez semplova.

Isti kod radi na **Windows x64, macOS (Apple Silicon + Intel) i Linux x64**. DSP jezgro (`Source/Core`, `Engines`, `Physics`, …) je čist C++20 bez ijedne zavisnosti; JUCE je samo omotač za VST3 / AU / Standalone.

## Najlakši put do gotovog plugina (bez instaliranja alata)

1. Na GitHubu otvorite karticu **Actions** → **Build** → **Run workflow** i izaberite sistem. Build se nikad ne pokreće sam.
2. Kad završi, preuzmite `TECTON-Windows`, `TECTON-macOS` ili `TECTON-Linux` sa dna stranice tog pokretanja.

## Kompajliranje na svom računaru

Treba vam CMake 3.22+, Git i kompajler: **Windows** Visual Studio 2022 ("Desktop development with C++"), **macOS** Xcode, **Linux** GCC 11+ ili Clang 14+.

| Sistem | Komanda u ovom folderu |
|---|---|
| Windows | `scripts\build.bat` |
| macOS / Linux | `sh scripts/build.sh` |

Linux paketi: `sudo apt install build-essential cmake git libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxext-dev libfreetype-dev libfontconfig1-dev`

JUCE 8.0.10 se preuzima sam. Ako ga već imate: `-DTECTON_JUCE_PATH=/putanja/do/JUCE`. Rezultat je u `build/TECTON_artefacts/Release/`.

Samo jezgro i testovi, bez JUCE-a: `cmake -B build -DTECTON_BUILD_PLUGIN=OFF && cmake --build build --config Release && ctest --test-dir build -C Release`

## Instalacija

| Sistem | VST3 | AU |
|---|---|---|
| Windows | `C:\Program Files\Common Files\VST3\` | – |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Linux | `~/.vst3/` | – |

Kopirajte cijeli `TECTON.vst3` (to može biti folder) i ponovo skenirajte pluginove u DAW-u. Build nije potpisan Apple/Microsoft sertifikatom. Na macOS-u zato jednom pokrenite: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/TECTON.vst3`

## Brzo korišćenje

- Kliknite na ime preseta za pretragu, snimanje, preimenovanje i brisanje. Fabrički preseti se ne mogu prepisati.
- **TECTONICS**: držite duboku tipku. *Plate Speed* određuje koliko brzo raste napon, *Cascade* koliko su veliki lomovi, *Strain* koliko se zvuk zateže.
- **RANDOM**: pravi nove zvukove ili varijacije trenutnog. Svaki korak se može poništiti (Undo).
- **INTERACTION**: prevucite sa jednog objekta na drugi i napravili ste vezu. Isključite *Note Trigger* na cilju ako želite da zvuči samo preko veze.
- Desni klik na bilo koju kontrolu: MIDI Learn, tačna vrijednost, reset. Dupli klik vraća podrazumijevanu vrijednost.
- **MENU**: veličina prozora 75–150 %, Init, All sound off.
- MPE (npr. Osmose): ADVANCED → uključite MPE i postavite isti *MPE Bend Range* kao na kontroleru.

## Stanje verzije 1.5.0

- Plugin je kompajliran i testiran na Linuxu, uključujući učitavanje VST3 fajla u host.
- Windows verzija se pravi na GitHubu (Actions → Build → Windows). macOS još nije kompajliran.
- Kategorija *Cinematic Textures* ima 55 masivnih, trzajnih i vraćenih preseta; ostale kategorije su iz verzije 1.1.0.

## Dokumentacija

`docs/ARCHITECTURE.md` – kako radi i zašto · `docs/PERFORMANCE.md` – izmjerene brzine · `docs/PRESETS.md` – zapis preseta · `CHANGELOG.md`

## Licence

Kod instrumenta je vaš. JUCE ima dvojnu licencu: AGPLv3 (tada i vaš plugin mora biti otvorenog koda) ili komercijalna JUCE licenca. Provjerite uslove na juce.com prije prodaje. Prije objave promijenite i `COMPANY_NAME`, `BUNDLE_ID` i `PLUGIN_MANUFACTURER_CODE` u `CMakeLists.txt`.
