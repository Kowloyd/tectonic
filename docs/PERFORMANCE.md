# Izmjerene performanse

Brojevi su iz verzije 1.1.0; TECTONICS (1.2.0) još nije izmjeren.

Mašina: virtuelni Intel Xeon 2,1 GHz (cloud), jedno jezgro, GCC 13 -O3, blok 256. Ovo nije M1 ni tipičan studijski računar; za svoj pokrenite `tecton_render bench`. "Worst block" uključuje smetnje drugih procesa na mašini.

| Case | kHz | Voices | Average CPU (one core) | Worst block |
|---|---|---|---|---|
| One engine: IMPACT                             |     48 |  8 |   4.4 % |   7.7 % |
| One engine: SPRING                             |     48 |  8 |   3.7 % |   5.0 % |
| One engine: FRICTION                           |     48 |  8 |   4.2 % |   7.5 % |
| One engine: RESONATOR                          |     48 |  8 |   4.7 % |   5.8 % |
| One engine: MEMBRANE                           |     48 |  8 |   2.5 % |   5.8 % |
| One engine: MOTION                             |     48 |  8 |   4.3 % |   8.7 % |
| Three engines                                  |     48 |  8 |  10.4 % |  16.1 % |
| Six engines                                    |     48 |  8 |  17.9 % |  25.2 % |
| Six engines, maximum polyphony                 |     48 | 16 |  32.7 % |  41.3 % |
| Six engines, 12 routes with feedback           |     48 | 16 |  50.8 % |  56.1 % |
| Everything: + sequencer, 12 mod slots, 6 effects |     48 | 16 |  52.7 % |  57.3 % |
| Six engines                                    |     96 |  8 |  35.6 % |  46.3 % |
| Six engines                                    |    192 |  8 |  72.3 % |  93.2 % |
