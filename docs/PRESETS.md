# Preseti

Fabrička banka je `Source/Presets/FactoryBank.inc`, jedan red po presetu: `Ime| zapis`.

| Oznaka | Značenje |
|---|---|
| `I0 S0 F0 R0 B0 M0` | uključuje IMPACT, SPRING, FRICTION, RESONATOR, MEMBRANE, MOTION sa modelom broj 0… |
| `dec=2` | parametar tog generatora (imena su u `Parameters.cpp`) |
| `T` | uključuje TECTONICS i otvara tu sekciju |
| `P V X Q O` | sekcije: fizika, glasovi, efekti, sekvencer, modulatori |
| `rt:I>R:c:.5:.2:.3:.4` | veza: izvor, cilj, vrsta (i c n f r k), send, coupling, feedback, damping |
| `ms:L1>reso.mat:.5` | modulacija |
| `ln1:R:x..X:10` | lane sekvencera: cilj, koraci (`x X o ? 2-8`), dužina koraka |
| `pt1:0,3,7` | visine aktivnih koraka |

Nakon izmjena pokrenite `tecton_render trim Source/Presets/FactoryTrim.inc` da se glasnoća ponovo izjednači, pa testove.
Korisnički preseti su tekstualni `.tecton` fajlovi. MPE, opseg pitch benda, kriva velocityja, performance kontrole i master se ne mijenjaju učitavanjem preseta.

## Spisak

      0  Metallic Percussion    Foundry Plate
      1  Metallic Percussion    Rail Strike
      2  Metallic Percussion    Bronze Ship Bell
      3  Metallic Percussion    Blacksmith
      4  Metallic Percussion    Oil Drum Hit
      5  Metallic Percussion    Dropped Wrenches
      6  Metallic Percussion    Submerged Gong
      7  Metallic Percussion    Tin Tray
      8  Metallic Percussion    Aluminium Kalimba
      9  Metallic Percussion    Brake Disc
     10  Metallic Percussion    Muted Anvil
     11  Metallic Percussion    Coin on Marble
     12  Metallic Percussion    Temple Sheet
     13  Metallic Percussion    Scaffold Pipes
     14  Metallic Percussion    Iron Clave
     15  Metallic Percussion    Chain Drop
     16  Metallic Percussion    Thunder Plate
     17  Metallic Percussion    Cowbell Cousin
     18  Metallic Percussion    Hubcap Splash
     19  Metallic Percussion    Girder Bass
     20  Metallic Percussion    Tuned Rasp Bell
     21  Metallic Percussion    Steel Pan Ghost
     22  Metallic Percussion    Doorframe
     23  Metallic Percussion    Hi-Hat of Nails
     24  Metallic Percussion    Sheet Snare
     25  Metallic Percussion    Pressure Vessel
     26  Metallic Percussion    Jeweller's Hammer
     27  Metallic Percussion    Split Cymbal
     28  Metallic Percussion    Tank Lid Roll
     29  Metallic Percussion    Forge Kick
     30  Resonant Objects       Singing Bowl
     31  Resonant Objects       Copper Tubes
     32  Resonant Objects       Marimba of Oak
     33  Resonant Objects       Kiln Bars
     34  Resonant Objects       Carbon Harp
     35  Resonant Objects       Deep Bowl Drone
     36  Resonant Objects       Bell Plate Piano
     37  Resonant Objects       Organ Pipes of Lead
     38  Resonant Objects       Hollow Log
     39  Resonant Objects       Celesta Machine
     40  Resonant Objects       Vibra Shaft
     41  Resonant Objects       Unequal Chimes
     42  Resonant Objects       Church Floor
     43  Resonant Objects       Stone Lithophone
     44  Resonant Objects       Bowed Vibraphone
     45  Resonant Objects       Lead Balloon
     46  Resonant Objects       Tin Whistle Rod
     47  Resonant Objects       Resonant Bottle Rack
     48  Resonant Objects       Temple Blocks Tuned
     49  Resonant Objects       Glocken Alloy
     50  Resonant Objects       Sympathetic Bowls
     51  Resonant Objects       Muffled Bronze
     52  Resonant Objects       Reed Organ in Wood
     53  Resonant Objects       Nickel Kora
     54  Resonant Objects       Ringing Rail
     55  Springs & Tension      Classic Boing
     56  Springs & Tension      Bridge Cable
     57  Springs & Tension      Slinky Drop
     58  Springs & Tension      Door Stopper
     59  Springs & Tension      Piano Wire
     60  Springs & Tension      Loose Clothesline
     61  Springs & Tension      Coil Reverb Kick
     62  Springs & Tension      Egg Slicer
     63  Springs & Tension      Suspension Bass
     64  Springs & Tension      Elastic Lead
     65  Springs & Tension      Trampoline
     66  Springs & Tension      Bow the Cable
     67  Springs & Tension      Garage Door
     68  Springs & Tension      Mattress
     69  Springs & Tension      Tension Pad
     70  Springs & Tension      Ukulele Spring
     71  Springs & Tension      Sproing Arp
     72  Springs & Tension      Clock Spring Unwinding
     73  Springs & Tension      Wire in Wind
     74  Springs & Tension      Tesla Coil
     75  Glass & Ceramic        Wine Glass
     76  Glass & Ceramic        Glass Harmonica
     77  Glass & Ceramic        Tea Cup
     78  Glass & Ceramic        Broken Bottles
     79  Glass & Ceramic        Crystal Bells
     80  Glass & Ceramic        Porcelain Steps
     81  Glass & Ceramic        Fingernail on Pane
     82  Glass & Ceramic        Glass Marimba
     83  Glass & Ceramic        Clay Pot
     84  Glass & Ceramic        Icicle Field
     85  Glass & Ceramic        Vacuum Tube
     86  Glass & Ceramic        Ceramic Rotor
     87  Glass & Ceramic        Light Bulb
     88  Glass & Ceramic        Greenhouse Rain
     89  Glass & Ceramic        Bowed Porcelain
     90  Glass & Ceramic        Glass Bass
     91  Glass & Ceramic        Snow Globe
     92  Glass & Ceramic        Tile Percussion
     93  Glass & Ceramic        Sand on Glass
     94  Glass & Ceramic        Fused Quartz
     95  Cinematic Textures     Tectonic Shift
     96  Cinematic Textures     Hull Under Pressure
     97  Cinematic Textures     Continental Drift
     98  Cinematic Textures     Subduction
     99  Cinematic Textures     Mine Collapse
    100  Cinematic Textures     Magma Chamber
    101  Cinematic Textures     Iron Lithosphere
    102  Cinematic Textures     Glacier Calving
    103  Cinematic Textures     Dam Under Load
    104  Cinematic Textures     Engine of the Earth
    105  Cinematic Textures     Cargo Hold
    106  Cinematic Textures     Monolith
    107  Cinematic Textures     Aftershocks
    108  Cinematic Textures     Deep Bore
    109  Cinematic Textures     Weight of the Mountain
    110  Cinematic Textures     Rift Opening
    111  Cinematic Textures     Abandoned Factory
    112  Cinematic Textures     Frozen Lake
    113  Cinematic Textures     Ghost Orchestra
    114  Cinematic Textures     Pendulum Hall
    115  Cinematic Textures     Rust Choir
    116  Cinematic Textures     Dust Devil
    117  Cinematic Textures     Subway Breath
    118  Cinematic Textures     Cathedral of Springs
    119  Cinematic Textures     Magnetic Storm
    120  Cinematic Textures     Clockwork Night
    121  Cinematic Textures     Dead Radio
    122  Cinematic Textures     Grinding Plates
    123  Cinematic Textures     Locked Giant
    124  Cinematic Textures     Teeth of the Fault
    125  Rhythmic Machines      Assembly Line
    126  Rhythmic Machines      Printing Press
    127  Rhythmic Machines      Sixteen Pistons
    128  Rhythmic Machines      Polymeter Foundry
    129  Rhythmic Machines      Gamelan Automaton
    130  Rhythmic Machines      Bouncing Bearings
    131  Rhythmic Machines      Tin Techno
    132  Rhythmic Machines      Swinging Gate
    133  Rhythmic Machines      Clock Repair
    134  Rhythmic Machines      Generative Kiln
    135  Rhythmic Machines      Ratchet Wrench
    136  Rhythmic Machines      Loom
    137  Rhythmic Machines      Hammered Sequence
    138  Rhythmic Machines      Train on Joints
    139  Rhythmic Machines      Dripping Cellar
    140  Rhythmic Machines      Broken Escalator
    141  Rhythmic Machines      Gear Bass
    142  Rhythmic Machines      Metronome Choir
    143  Rhythmic Machines      Pneumatic Funk
    144  Rhythmic Machines      Marble Run
    145  Rhythmic Machines      Typewriter Ensemble
    146  Rhythmic Machines      Reactor Pulse
    147  Rhythmic Machines      Spring Loom
    148  Rhythmic Machines      Carousel
    149  Rhythmic Machines      Factory Reset
    150  Experimental           Self-Aware Spring
    151  Experimental           Impossible Bell
    152  Experimental           Gravity Well
    153  Experimental           Melting Point
    154  Experimental           Feedback Garden
    155  Experimental           Broken Physics
    156  Experimental           Quantum Marbles
    157  Experimental           Stick-Slip Oscillator
    158  Experimental           Material Scanner
    159  Experimental           Granular Teeth
    160  Experimental           Tension Meltdown
    161  Experimental           Inverse Impact
    162  Experimental           Collider
    163  Experimental           Hysteresis
    164  Experimental           Radio Isotope
    165  Experimental           Folded Drum
    166  Experimental           Time Crystal
    167  Experimental           Bowed Earthquake
    168  Experimental           Antigravity Bounce
    169  Experimental           Plasma Sheet
    170  Experimental           Ouroboros
    171  Experimental           Nervous System
    172  Experimental           Slow Glass
    173  Experimental           Mass Extinction
    174  Experimental           Zero Kelvin
    175  Hybrid Instruments     Struck and Bowed
    176  Hybrid Instruments     Spring Piano
    177  Hybrid Instruments     Tuned Machinery
    178  Hybrid Instruments     Bell and Bone
    179  Hybrid Instruments     Rubbed Strings
    180  Hybrid Instruments     Drumhead Koto
    181  Hybrid Instruments     Glass Wood Duo
    182  Hybrid Instruments     Prepared Piano
    183  Hybrid Instruments     Bronze Pad Hammer
    184  Hybrid Instruments     Kinetic Bass
    185  Hybrid Instruments     Metal Reed
    186  Hybrid Instruments     Tension Drum Kit
    187  Hybrid Instruments     Clay Flute
    188  Hybrid Instruments     Rolling Chords
    189  Hybrid Instruments     Cable Cello
    190  Hybrid Instruments     Membrane Marimba
    191  Hybrid Instruments     Six Bodies
    192  Hybrid Instruments     Copper Keys
    193  Hybrid Instruments     Bowl and Cable
    194  Hybrid Instruments     Expressive Friction Lead
    195  Hybrid Instruments     Breath and Bronze
    196  Hybrid Instruments     Clockwork Harp
    197  Hybrid Instruments     Heavy Water Organ
    198  Hybrid Instruments     Fractured Celeste
    199  Hybrid Instruments     Tecton
