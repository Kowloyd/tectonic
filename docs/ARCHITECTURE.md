# Arhitektura

## Tok signala

```
MIDI / MPE ─┐
Sekvencer ──┴► VoiceManager (16) ► Voice ┬ modulacija (12 slotova)
                                         ├ fizika (8 osobina + 4 makroa)
                                         ├ matrica interakcija (12 veza) ◄─┐
                                         └ 6 generatora ───────────────────┘
6 stereo kanala ► tijelo (body) ► mixer ► saturation ► spectral ► transient ┐
        └ send ► delay ► (dio) ► reverb ────────────────────┴► spatializer ► master ► limiter
```

Sve se računa u blokovima od 32 uzorka, nezavisno od veličine bafera hosta. Zato je zvuk identičan za svaku veličinu bafera (postoji test). Cijena: MIDI događaj se poravnava na 32 uzorka (0,67 ms na 48 kHz).

## Šest generatora (`EngineBase`)

Interfejs: `noteOn`, `strike` (impuls iz matrice ili sekvencera), `render` (prima silu i savijanje iz matrice), `isSelfDriven`, lista događaja.

| Generator | Metoda |
|---|---|
| IMPACT | Hertzov kontakt (trajanje ~ masa^0,4, tvrdoća^-0,4, brzina^-0,2) u modalno tijelo do 32 moda; pozicija udarca množi svaki mod njegovim stvarnim oblikom |
| SPRING | dva spregnuta digitalna talasovoda, all-pass disperzija, visina iz korijena(napetost/masa)/dužina, tačna kompenzacija faznog kašnjenja, napetost raste sa amplitudom |
| FRICTION | stick-slip sila po Stribeckovoj krivoj prema stvarnoj brzini površine rezonantnog tijela + slučajni mikroudari o neravnine |
| RESONATOR | štimovana modalna tijela; udarac ili ograničena samooscilacija (gudalo) |
| MEMBRANE | redukovani modalni model (Besselove nule); veliki pokret diže napetost i kubno prebacuje energiju u više modove |
| MOTION | simulacija krutih tijela (kotrljanje, klatno, točak, odskakanje, sudari, zupčanici); svaki sudar je događaj sa energijom |

## Matrica interakcija

Izvor se čita iz prethodnog bloka, pa svaka petlja sadrži kašnjenje i redoslijed generatora ne mijenja zvuk. Šest vrsta sile: impuls, kontinualna, šum, trenje, rezonantna, sudar. *Coupling* savija napetost cilja, *Feedback* vraća pokret izvoru. Stabilnost: ulazna sila je zasićena i množi se sa 1/(1+4E²+6E⁴), gdje je E nivo cilja, pa sila teži nuli kad energija raste.

## Tectonics (`Source/Physics/Tectonics.h`)

Red od 64 bloka (Burridge-Knopoff / Olami-Feder-Christensen). Blok koji pređe čvrstoću klizne i preda dio napona susjedima, pa lom putuje rasjedom. Iznad toga je ciklus: zaključan rasjed puni naboj, zatim cijeli popušta. Klizanje udara generatore preko `strike`, napon pritiska FRICTION, gudalo i trljanu membranu i podiže visinu svega (*Strain*). Konstrukcija je mreža od 12 dugih zasićenih putanja (10–90 ms) koja nosi sve zajedno.

## Pravila audio niti

Bez alokacije (test broji svaku), bez mutexa, bez pristupa fajlovima. Parametri i koraci sekvencera su `std::atomic`; MIDI promjene idu hostu kroz lock-free red. Tiha tijela spavaju. Svaki izlaz se provjerava na NaN i ograničava.

## Odluke i kompromisi

- Modovi koriste 32-bitne brojeve radi SIMD-a (petlje fiksne dužine 8 koje kompajler vektorizuje); SVF i DC filteri su 64-bitni.
- Koeficijenti se mijenjaju jednom po bloku. Coupling zato ne može prenijeti modulaciju bržu od oko 700 Hz na 48 kHz.
- Spectral Shaper je banka vršnih filtera koja prati odsviranu notu, a ne FFT, da ne bi uveo kašnjenje.
- Saturacija ima 2x oversampling (oko 0,3 ms kašnjenja, nije prijavljeno hostu).
- Koraci sekvencera nisu parametri za automatizaciju (512 komada), već dio stanja projekta i preseta.
- `Tuned Mode` je podrazumijevano uključen; tada globalna masa ne mijenja visinu, ali napetost SPRING-a i MEMBRANE-a je mijenja, jer je to njihova fizika.

## Rizici koje treba provjeriti

- Osmose i drugi MPE kontroleri nisu testirani fizički; mapiranja su podesiva.
- Zvučni karakter je provjeren mjerenjem (spektar, štimovanje, opadanje), ne slušanjem.
