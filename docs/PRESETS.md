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
    125  Cinematic Textures     Grinding Plates Gritty
    126  Cinematic Textures     Locked Giant Gritty
    127  Cinematic Textures     Teeth of the Fault Gritty
    128  Cinematic Textures     Grinding Plates Raw
    129  Cinematic Textures     Locked Giant Raw
    130  Cinematic Textures     Teeth of the Fault Raw
    131  Cinematic Textures     Hull Under Pressure Classic
    132  Cinematic Textures     Tectonic Shift Classic
    133  Cinematic Textures     Monolith Classic
    134  Cinematic Textures     Falling Satellites
    135  Cinematic Textures     Infinite Bronze
    136  Cinematic Textures     Slow Collapse
    137  Cinematic Textures     Undertow
    138  Cinematic Textures     Signal from the Deep
    139  Cinematic Textures     Glacier Calving Classic
    140  Cinematic Textures     Breathing Metal
    141  Cinematic Textures     Ritual Circle
    142  Cinematic Textures     Shattered Horizon
    143  Cinematic Textures     Oxide Drift
    144  Cinematic Textures     Elevator Shaft
    145  Cinematic Textures     Aurora Engine
    146  Cinematic Textures     Iron Lung
    147  Cinematic Textures     Vault Opening
    148  Cinematic Textures     Weightless
    149  Cinematic Textures     Black Sand
    150  Rhythmic Machines      Assembly Line
    151  Rhythmic Machines      Printing Press
    152  Rhythmic Machines      Sixteen Pistons
    153  Rhythmic Machines      Polymeter Foundry
    154  Rhythmic Machines      Gamelan Automaton
    155  Rhythmic Machines      Bouncing Bearings
    156  Rhythmic Machines      Tin Techno
    157  Rhythmic Machines      Swinging Gate
    158  Rhythmic Machines      Clock Repair
    159  Rhythmic Machines      Generative Kiln
    160  Rhythmic Machines      Ratchet Wrench
    161  Rhythmic Machines      Loom
    162  Rhythmic Machines      Hammered Sequence
    163  Rhythmic Machines      Train on Joints
    164  Rhythmic Machines      Dripping Cellar
    165  Rhythmic Machines      Broken Escalator
    166  Rhythmic Machines      Gear Bass
    167  Rhythmic Machines      Metronome Choir
    168  Rhythmic Machines      Pneumatic Funk
    169  Rhythmic Machines      Marble Run
    170  Rhythmic Machines      Typewriter Ensemble
    171  Rhythmic Machines      Reactor Pulse
    172  Rhythmic Machines      Spring Loom
    173  Rhythmic Machines      Carousel
    174  Rhythmic Machines      Factory Reset
    175  Experimental           Self-Aware Spring
    176  Experimental           Impossible Bell
    177  Experimental           Gravity Well
    178  Experimental           Melting Point
    179  Experimental           Feedback Garden
    180  Experimental           Broken Physics
    181  Experimental           Quantum Marbles
    182  Experimental           Stick-Slip Oscillator
    183  Experimental           Material Scanner
    184  Experimental           Granular Teeth
    185  Experimental           Tension Meltdown
    186  Experimental           Inverse Impact
    187  Experimental           Collider
    188  Experimental           Hysteresis
    189  Experimental           Radio Isotope
    190  Experimental           Folded Drum
    191  Experimental           Time Crystal
    192  Experimental           Bowed Earthquake
    193  Experimental           Antigravity Bounce
    194  Experimental           Plasma Sheet
    195  Experimental           Ouroboros
    196  Experimental           Nervous System
    197  Experimental           Slow Glass
    198  Experimental           Mass Extinction
    199  Experimental           Zero Kelvin
    200  Hybrid Instruments     Struck and Bowed
    201  Hybrid Instruments     Spring Piano
    202  Hybrid Instruments     Tuned Machinery
    203  Hybrid Instruments     Bell and Bone
    204  Hybrid Instruments     Rubbed Strings
    205  Hybrid Instruments     Drumhead Koto
    206  Hybrid Instruments     Glass Wood Duo
    207  Hybrid Instruments     Prepared Piano
    208  Hybrid Instruments     Bronze Pad Hammer
    209  Hybrid Instruments     Kinetic Bass
    210  Hybrid Instruments     Metal Reed
    211  Hybrid Instruments     Tension Drum Kit
    212  Hybrid Instruments     Clay Flute
    213  Hybrid Instruments     Rolling Chords
    214  Hybrid Instruments     Cable Cello
    215  Hybrid Instruments     Membrane Marimba
    216  Hybrid Instruments     Six Bodies
    217  Hybrid Instruments     Copper Keys
    218  Hybrid Instruments     Bowl and Cable
    219  Hybrid Instruments     Expressive Friction Lead
    220  Hybrid Instruments     Breath and Bronze
    221  Hybrid Instruments     Clockwork Harp
    222  Hybrid Instruments     Heavy Water Organ
    223  Hybrid Instruments     Fractured Celeste
    224  Hybrid Instruments     Tecton
