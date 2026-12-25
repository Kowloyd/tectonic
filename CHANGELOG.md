# Changelog

## 1.5.0 – Randomize
- RANDOM: novi masivni zvuk, novi zvuk iz cijele banke, varijacija trenutnog zvuka (malo, jasno, divlje), samo generatori, samo tektonika ili samo efekti. Undo do 50 koraka. Glasnoća se sama izjednačava.
- Vraćeno 15 ranije uklonjenih Cinematic preseta i 4 ranije verzije (Classic). Ukupno 225 preseta.

## 1.4.1
- Judder Character: Round, Gritty, Raw. Vraćena oba ranija izvora trzaja.
- Šest vraćenih preseta: Grinding Plates, Locked Giant i Teeth of the Fault u verzijama Gritty (1.3.1) i Raw (1.3.0). Ukupno 206 preseta.

## 1.4.0 – dublji trzaji, kontrola pulsa
- Trzaj je dublji i zaobljen (težište 60–130 Hz). Judder Tone ide od oblog do hrapavog.
- Keep Pulsing: puls traje dok je tipka pritisnuta.
- Judder Rate 0,5–20 Hz, Pulse Sync sa podjelom takta, modulacioni točkić ubrzava puls do 4 puta, Judder Rate i Plate Speed su ciljevi modulacije.

## 1.3.1
- Trzaji: manje šuma i hrapavosti, više čistog basa; masivni preseti ulaze u limiter 3,5 dB tiše.

## 1.3.0 – Judder
- Rasjed se može otkidati u teškim, skoro ravnomjernim trzajima, sa pauzom i završnim udarcem. Mjera je snimak autora: oko 7,4 trzaja u sekundi.
- Nove kontrole: Judder, Judder Rate. Novi preseti: Grinding Plates, Locked Giant, Teeth of the Fault.

## 1.2.1 – čist zvuk
- Limiter gleda 3 ms unaprijed i spušta jačinu glatko; kašnjenje se prijavljuje hostu.
- Udarci i krhotine se nikad ne prekidaju; mikrokontakti imaju trajanje.
- Spori, teški kontakti trenja guraju umjesto da tikću: nestalo je stalno pucketanje.
- Bas je linearan do izlaza; gornji tonovi se dodaju jednom, srazmjerno. Konstrukcija i tlo više ne krče.
- Sile trenja, gudala, membrane i matrice mijenjaju se postepeno, a ne u koracima.
- Manje i krupnijih krhotina.

## 1.2.0 – TECTONICS
- Simulacija rasjeda (64 bloka, seizmički ciklus): napon raste, veliki lom, naknadni potresi. Pokreće svih šest generatora dok je tipka pritisnuta.
- Tlo (tijelo od oko 27 Hz), krhotine, zajednička konstrukcija čija visina prati napon, spori drift svih objekata, Weight i Density na izlazu.
- Dva nova izvora modulacije: Fault Stress i Fault Rupture. Fault Drive po generatoru.
- 16 novih masivnih preseta u kategoriji Cinematic Textures.

## 1.1.0 – dizajn zvuka
- Novo tijelo (Body, Body Size) za svaki generator: gusta, stalna stereo rezonanca kućišta.
- Modalna tijela imaju do 32 moda sa sporijim pratiocima (treperenje, dvostepeno opadanje) i gustim gornjim opsegom.
- Dodir ima teksturu mikrokontakata; svaki udarac je drugačiji. Jaka vibracija se preliva u više modove.
- Gudalo RESONATOR-a je neravnomjerno i čuje se samo za sebe.
- SPRING: gubitak visokih frekvencija zavisi od vremena, pa niske opruge više ne šište.
- Reverb ima rane refleksije, pre-delay i filter za bas.
- 67 fabričkih preseta sa jednim generatorom redizajnirano u slojeve; sva glasnoća ponovo izjednačena.

## 1.0.0
- Šest generatora, 37 modela objekata, globalna fizika i 4 makroa.
- Matrica interakcija sa 12 veza i 6 vrsta sile.
- 16 glasova: poly, mono, legato, unison, chord; četiri načina krađe glasova.
- MPE donja zona, MPE Configuration Message, MIDI Learn.
- 2 LFO, 2 ADSR, 2 random, S&H, motion izvor, 12 slotova modulacije.
- Sekvencer 4 x 16 i ponovljivi generativni režim.
- Šest efekata, limiter, mixer.
- 200 fabričkih preseta, korisnička banka.
- 16 grupa automatskih testova jezgra i test plugina sa interfejsom.
