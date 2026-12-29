R"BANK(
#Metallic Percussion
Foundry Plate| I0 hard=.7 dec=4 pos=.22 noise=.3 rev=.2 body=.6 bsize=.7 B1 trig=0 level=-9 tune=-12 mat=0 res=6 inst=.4 rt:I>B:c:.55:.15 F0 level=-24 speed=.7 res=.4 atk=.001 ring=.1 X revtype=2 revdec=2.5
Rail Strike| I1 hard=.8 dec=5 pos=.12 mat=.2 tune=-12 mass=.5 rev=.25 S5 trig=0 level=-8 tune=-24 res=9 disp=.7 rt:I>S:i:.6:.2 I1 body=.5 X revtype=2 revdec=3
Bronze Ship Bell| I2 mat=1 dec=9 damp=.08 hard=.9 tune=-5 pos=.4 rev=.3 X revtype=1 revdec=4 F0 trig=0 level=-20 res=.8 tune=7 rt:I>F:i:.5 R1 trig=0 level=-17 mat=1 tune=-5 res=12 geo=.6 bright=.7 rt:I>R:c:.6:.12 I2 I2 body=.5 bsize=.8 noise=.35 ms:L2>reso.level:.12 O l2rate=.6
Blacksmith| I3 hard=.92 dec=2.2 mass=.6 noise=.35 tune=5 rev=.12 I3 body=.7 bsize=.6 B1 trig=0 level=-12 res=2.5 tune=5 rt:I>B:k:.7 M3 level=-15 rate=6 dens=.2 size=.15 tune=12 energy=.4 rev=.3 X revtype=0 revdec=1.4
Oil Drum Hit| I4 hard=.45 dec=1.2 mass=.6 tune=-10 res=.8 B1 level=-14 tune=-12 res=1 exc=.4
Dropped Wrenches| I5 hard=.85 dec=1.6 var=.7 M3 level=-10 rate=5 dens=.5 size=.2 damp=.4 rand=.5
Submerged Gong| B1 mat=1 diam=.85 etype=0 exc=.9 res=9 inst=.35 tune=-12 noise=.05 rev=.4 X revtype=2 revdec=5 I0 level=-16 mat=1 hard=.3 mass=1 dec=5 tune=-19 rt:I>B:c:.5 ms:E1>mem.tens:-.12 B1 noise=.2 body=.5 bsize=.9 O e1a=1.5 e1s=1
Tin Tray| I0 mat=2 hard=.75 dec=.7 pos=.6 inh=.3 noise=.55 damp=.1 I0 body=.5 M4 level=-14 mat=2 rate=9 dens=.4 size=.2 tune=5 damp=.7 rand=.6 B2 trig=0 level=-11 res=.8 thick=.7 rt:I>B:k:.6
Aluminium Kalimba| I1 mat=2 hard=.4 dec=1.8 pos=.05 noise=.05 tune=12 res=.75 dly=.25 I1 body=.75 bsize=.5 noise=.3 I1 hard=.5 M5 level=-60 R3 level=-13 mat=5 res=2 tune=0 bright=.6 rt:I>R:c:.3 F3 level=-60 S2 trig=0 level=-17 tune=12 res=.5 nonl=.6 rt:I>S:k:.6 X revdec=1.6
Brake Disc| I2 mat=0 inh=.55 hard=.8 dec=3 tune=3 noise=.2 rev=.1 X sat=1 satdrv=.35 sattype=0 S3 trig=0 level=-13 tune=3 res=2 inst=.4 rt:I>S:c:.5 F5 trig=0 level=-16 res=.6 rt:I>F:i:.5 I2 body=.5
Muted Anvil| I3 hard=.6 dec=.25 damp=.6 mass=.75 tune=-7 noise=.4 P damp=.75 I3 body=.8 bsize=.75 B0 level=-9 tune=-19 res=.35 exc=.7 mat=5 rt:I>B:i:.4 X tr=1 tratk=.3
Coin on Marble| I5 mat=1.4 hard=1 mass=.05 dec=.8 tune=24 level=-8 M3 rate=9 size=.05 dens=0 damp=.5 tune=24 level=-12
Temple Sheet| B1 mat=.8 thick=.6 res=6 exc=.6 tune=0 pos=.55 I2 level=-10 mat=1 dec=8 tune=-12 rt:I>B:c:.4 X revtype=1
Scaffold Pipes| R2 mat=2 bright=.85 res=3 inh=.8 tune=-12 geo=.6 I1 level=-12 hard=.9 dec=.5
Iron Clave| I1 hard=.95 mass=.1 dec=.18 tune=17 noise=.1 damp=.5 res=.9 I1 body=.6 bsize=.25 I6 level=-6 R4 level=-14 mat=4 tune=17 res=.3 rev=.4 X revtype=1 revdec=1.8
Chain Drop| M4 rate=11 dens=1 size=.12 damp=.6 rand=.8 det=0 energy=.7 mass=.3 tune=10 rev=.15 ring=.5 F0 trig=0 level=-13 res=.5 tune=10 rt:M>F:i:.5 M4 body=.5 bsize=.25
Thunder Plate| B1 diam=1 mat=0 res=12 exc=1 inst=.8 noise=.4 tune=-19 rev=.35 X revtype=2 revdec=6 sat=1 satdrv=.3 S1 trig=0 level=-10 tune=-24 res=10 inst=.6 rt:B>S:c:.6:.3 M0 level=-20 rate=3 dens=1 size=.9 tune=-19 rt:M>B:c:.4 B1 body=.5 bsize=1
Cowbell Cousin| I4 hard=.8 mass=.2 dec=.45 tune=7 pos=.8 noise=.15 mat=.5 X sat=1 satdrv=.45 sattype=3 I4 body=.7 bsize=.3 I4 noise=.4 R4 level=-13 mat=.5 tune=7 res=.6 bright=.8 inh=.8 rev=.25 X revdec=1.2
Hubcap Splash| I0 mat=1.7 inh=.6 dec=2.4 hard=.65 pos=.85 var=.35 noise=.6 tune=7 X tr=1 tratk=.5 trsus=-.3 M2 level=-13 rate=9 dens=.3 rot=.9 size=.3 mat=1.5 tune=7 damp=.4 rev=.3 I0 body=.45 rt:I>M:i:.3
Girder Bass| I1 hard=.35 mass=.9 dec=6 tune=-24 pos=.02 res=.9 S5 level=-12 tune=-12 res=3 rt:I>S:i:.6
Tuned Rasp Bell| I2 mat=1.2 dec=3 F0 level=-16 speed=.6 res=.6 ring=.3 atk=.001 rt:F>I:n:.4 rev=.2
Steel Pan Ghost| B2 mat=.4 tens=.6 etype=0 exc=.6 res=2.2 inh=.1 noise=.05 pos=.25 I2 level=-14 mat=1 dec=1.6 hard=.35
Doorframe| I4 mat=5.4 hard=.7 dec=.9 noise=.7 tune=-14 B0 level=-9 tune=-10 res=.4 mat=6 exc=.7
Hi-Hat of Nails| I5 inh=1 hard=1 mass=0 dec=.35 damp=.02 pos=.9 tune=26 noise=.8 var=.6 level=-9 F3 trig=0 level=-7 mat=0 tune=24 res=.2 noise=1 rough=1 rt:I>F:i:.7 I5 body=.5 bsize=.1 M4 level=-14 rate=25 size=0 dens=1 tune=24 damp=.9 rand=.9
Sheet Snare| B2 etype=1 exc=.8 res=.7 noise=.9 tens=.7 thick=.5 tune=2 I0 level=-13 dec=.3 noise=1 tune=14
Pressure Vessel| I4 dec=5 hard=.3 mass=.8 tune=-17 res=.95 mat=0 rt:I>R:r:.5 R1 level=-10 trig=0 res=9 rev=.4 X revtype=1
Jeweller's Hammer| I3 mat=1 mass=.02 hard=.9 dec=1.1 tune=22 noise=.05 dly=.3 X dlytime=.07 dlysync=0 dlyfb=.5 dlyres=.6 R3 level=-12 mat=1 tune=22 res=2 bright=.7 M3 level=-13 rate=8 size=.02 dens=.1 tune=22 mat=1 damp=.4 I3 body=.7 bsize=.15 rev=.3 X revdec=1.5
Split Cymbal| B1 etype=1 mat=1 thick=.1 res=5 inst=1 inh=.9 noise=.7 tune=9 exc=.7 damp=.05 B1 body=.35 bsize=.2 I0 level=-14 inh=.8 tune=16 dec=3 hard=.9 rt:I>B:n:.5 F0 trig=0 level=-18 tune=9 rt:B>F:c:.4 ms:E1>mem.damp:.3 O e1a=2 e1s=1
Tank Lid Roll| I0 hard=.6 dec=3 tune=-9 M5 trig=1 level=-60 sync=1 div=10 dens=.5 rt:M>I:i:.75
Forge Kick| B0 tune=-20 tens=.45 res=.9 exc=1 etype=0 noise=.1 I3 level=-15 dec=.12 hard=.8 tune=-5 X sat=1 satdrv=.4 sattype=1 tr=1 tratk=.4)BANK"
R"BANK(
#Resonant Objects
Singing Bowl| R1 mat=1 res=18 bright=.25 geo=.25 exc=.55 harm=.35 atk=.6 rev=.35 X revtype=1 revdec=5 F2 level=-19 mat=1 speed=.3 pres=.4 res=3 atk=.7 noise=.4 tune=0 rt:F>R:c:.35 I2 level=-15 mat=1 dec=6 hard=.3 tune=-12 R1 body=.4 inst=.15 ms:L2>reso.harm:.15 ms:R2>reso.geo:.3
Copper Tubes| R2 mat=1.1 res=5 bright=.55 inh=.35 harm=.45 R2 body=.55 bsize=.6 bright=.7 geo=.35 rev=.3 I4 level=-11 mat=1 dec=.4 hard=.7 noise=.6 var=.5 S5 trig=0 level=-13 res=3 disp=.4 rt:R>S:r:.5 ms:VE>reso.bright:.25 X revdec=2.6 revtype=1
Marimba of Oak| R3 mat=5 res=9 size=.7 bright=.35 harm=.4 rev=.12 R3 body=.8 bsize=.8 bright=.5 I6 level=-10 hard=.5 mass=.6 dec=.25 noise=.5 tune=-12 B0 trig=0 level=-10 tune=0 res=.6 mat=5 rt:R>B:c:.4 ms:VE>reso.bright:.25
Kiln Bars| R4 mat=4 res=6 bright=.6 harm=.55 geo=.15 R4 body=.6 I7 level=-10 mat=4 dec=.5 noise=.6 tune=12 var=.4 B4 trig=0 level=-10 res=1 mat=5 tune=-12 rt:R>B:k:.5 R4 rev=.3 X revtype=1 revdec=1.8
Carbon Harp| R5 mat=1.6 res=4 bright=.5 pos=.12 geo=.1 harm=.55 rev=.2 R5 body=.75 bsize=.65 rev=.3 S4 level=-11 res=2.5 disp=.35 mat=1 nonl=.25 rt:R>S:c:.4:.1 I6 level=-20 dec=.05 noise=.8 ms:VE>reso.bright:.3 X revtype=1
Deep Bowl Drone| R1 mat=.8 tune=-24 exc=1 atk=1.5 res=20 bright=.15 inst=.2 geo=.5 rev=.3 X revtype=1 F2 level=-16 tune=-24 mat=1 speed=.2 pres=.7 res=5 atk=2 inst=.4 rt:F>R:c:.5 B1 trig=0 level=-13 tune=-12 res=9 rt:R>B:c:.4 R1 body=.5 bsize=1 bright=.35 ms:L2>reso.harm:.3 O l2rate=.09
Bell Plate Piano| R4 mat=1 inh=.35 res=7 bright=.5 I0 level=-20 dec=.3 hard=.5 tune=12
Organ Pipes of Lead| R2 mat=1 exc=.95 inh=0 atk=.08 res=2.5 bright=.4 harm=.6 ring=.4 V spread=.5 R2 body=.6 bsize=.9 inst=.15 rev=.35 F3 level=-17 mat=2 atk=.05 noise=1 speed=.7 rough=.5 res=.2 tune=12 rt:F>R:n:.3 I4 level=-18 dec=.12 noise=.8 X revtype=1 revdec=3.5
Hollow Log| R3 mat=5 res=5 tune=-12 bright=.2 harm=.25 pos=.5 I6 level=-10 hard=.3 tune=-12
Celesta Machine| R0 mat=.6 res=3.5 bright=.7 tune=12 harm=.5 I1 level=-22 hard=.9 dec=.1 tune=24
Vibra Shaft| R3 mat=2 res=9 bright=.35 lrate=5.5 ldepth=.45 ldest=1 X szmove=.35 szrate=5.5 R3 body=.6 bsize=.7 bright=.5 rev=.3 I1 level=-15 mat=2 dec=.4 hard=.7 noise=.5 tune=12 M2 trig=0 level=-60 S5 trig=0 level=-14 res=5 rt:R>S:c:.4 X revtype=1
Unequal Chimes| R2 mat=2 inh=.95 res=9 bright=.6 geo=.8 tune=12 rev=.3 dly=.2 M1 level=-11 mat=2 rate=.9 dens=.4 size=.1 tune=19 damp=.15 space=.9 R2 body=.4 R2 rev=.45 rt:M>R:i:.35 X revtype=1 revdec=4
Church Floor| R1 mat=.9 tune=-12 res=12 bright=.4 harm=.7 rev=.55 X revtype=1 revdec=8 I0 level=-13 mat=3.5 mass=1 hard=.4 tune=-19 dec=2 R1 body=.6 bsize=1 B1 trig=0 level=-12 tune=-24 res=8 rt:R>B:r:.5 rt:I>B:i:.5
Stone Lithophone| R4 mat=4.4 res=11 bright=.55 harm=.3 inh=.6 size=.8 rev=.18 R4 body=.7 bsize=.6 I7 level=-9 mat=4.6 hard=.7 dec=.35 noise=.8 var=.5 R4 rev=.35 F3 trig=0 level=-18 rt:I>F:i:.4 X revtype=1 revdec=2.5
Bowed Vibraphone| R3 mat=1.8 exc=1 atk=.35 res=8 bright=.3 inst=.1 rev=.3 X revtype=1 R3 body=.55 F2 level=-18 mat=1.5 speed=.35 pres=.45 res=2 atk=.3 rt:F>R:c:.3 S5 trig=0 level=-14 res=8 rt:R>S:r:.5 ms:R2>reso.bright:.35 ms:L1>reso.level:.1 O l1rate=4.6
Lead Balloon| R5 mat=5.8 res=8 tune=-19 bright=.15 geo=.7 inst=.3 harm=.2 X sp=1 spharm=.5 B0 level=-7 tune=-19 res=1.5 mat=6 exc=.6 rt:R>B:c:.4 R5 body=.8 bsize=1 S1 trig=0 level=-15 tune=-19 res=5 nonl=.8 rt:B>S:c:.5
Tin Whistle Rod| R2 mat=2 exc=.8 atk=.03 res=1.2 tune=12 bright=.8 ring=.15 inh=.1 lrate=6 ldepth=.08 F3 level=-15 mat=2 tune=24 noise=1 rough=.6 speed=.8 atk=.02 res=.15 rt:F>R:n:.35 R2 body=.5 inst=.2 rev=.3 X revtype=1 revdec=2
Resonant Bottle Rack| R4 mat=3 exc=.35 res=3 bright=.45 harm=.2 pos=.7 rt:R>R:c:.3 V spread=.9
Temple Blocks Tuned| R3 mat=5.2 res=2.4 bright=.8 harm=.75 pos=.15 tune=5 R3 body=.85 bsize=.45 I6 level=-6 hard=.7 dec=.4 noise=.5 var=.4 tune=-7 B3 trig=0 level=-10 mat=5 res=.4 tune=-7 rt:I>B:k:.6 R3 rev=.3 X revtype=1 revdec=1.6
Glocken Alloy| R3 mat=.3 res=8 tune=24 bright=.85 harm=.6 level=-9 rev=.25 I5 level=-22 mat=0 hard=1 dec=.3 tune=24 noise=.7 R3 body=.55 bsize=.2 M3 level=-20 size=0 rate=11 tune=24 damp=.6 dens=0 X revtype=1 revdec=3
Sympathetic Bowls| R1 mat=1.1 res=14 bright=.35 rt:R>R:r:.7:0:0:.2 R1 rev=.25 V spread=.8
Muffled Bronze| R1 mat=1 res=1.4 damp=.8 bright=.2 harm=.3 tune=-5 ring=.4 B0 level=-10 mat=5.5 tune=-17 res=.5 exc=.5 noise=.6 R1 body=.8 bsize=.8 bright=.4 I2 level=-14 mat=1 damp=.7 dec=1 tune=-17 rev=.3
Reed Organ in Wood| R5 mat=4.8 exc=1 atk=.05 inh=.05 res=1.5 bright=.75 harm=.75 ring=.2 X sat=1 satdrv=.25 sattype=3 R5 body=.85 bsize=.45 inst=.15 F4 level=-17 speed=.6 pres=.5 res=.2 noise=.7 atk=.04 rt:F>R:f:.4 I6 level=-20 dec=.06 noise=1 R5 rev=.25
Nickel Kora| R5 mat=1.2 res=2.8 bright=.65 pos=.08 inh=.52 S4 level=-13 res=2 disp=.2 dly=.15
Ringing Rail| R3 mat=0 inh=.75 res=15 bright=.7 tune=-7 harm=.7 geo=.4 rev=.2 X revtype=2 I1 level=-11 mat=0 hard=.9 noise=.5 dec=2 tune=-7 S5 trig=0 level=-10 tune=-19 res=12 disp=.8 rt:R>S:c:.5:.2 rt:I>S:i:.5 R3 body=.5)BANK"
R"BANK(
#Springs & Tension
Classic Boing| S0 res=3 disp=.7 nonl=.45 inst=.05 S0 disp=.8 mat=.5 body=.8 bsize=.6 B2 trig=0 level=-9 tune=-5 res=1.2 thick=.6 rt:S>B:k:.7:0:.2 M3 trig=0 level=-60 I4 level=-14 dec=.3 hard=.5 tune=-12 rt:I>S:c:.4 rev=.25 X revtype=0 revdec=1.6
Bridge Cable| S5 tune=-24 res=14 disp=.6 tens=.6 len=.6 rev=.3 X revtype=2 revdec=4 S5 body=.6 bsize=1 damp=.45 B1 trig=0 level=-11 tune=-24 res=8 rt:S>B:c:.5 R2 trig=0 level=-13 tune=-12 res=9 rt:S>R:r:.5 I1 level=-16 mass=.8 hard=.6 tune=-12 ms:E1>spr.tens:.04 O e1a=3 e1s=1
Slinky Drop| S3 res=4 disp=1 nonl=.6 tune=-12 exc=.9 dly=.2 M3 level=-13 rate=4 dens=.7 size=.3 mat=.5 tune=0 rt:M>S:i:.55 S3 body=.6 rev=.3
Door Stopper| S2 res=.8 disp=.5 nonl=.9 tune=-17 inst=.15 exc=1 P elas=.8 S2 body=1 bsize=.85 I6 level=-8 dec=.3 hard=.5 mass=.8 tune=-17 B4 trig=0 level=-9 tune=-17 mat=5 res=.5 rt:S>B:c:.6 rev=.25
Piano Wire| S4 res=7 disp=.15 nonl=.05 damp=.15 inst=0 mat=0 S4 body=.9 bsize=.9 disp=.25 I6 level=-11 mat=5.5 hard=.35 mass=.7 dec=.12 noise=.5 tune=-12 S4 inst=.08 rev=.25 R5 trig=0 level=-13 mat=.5 res=6 rt:S>R:r:.5:0:.1 ms:VE>spr.exc:.2 V spread=.5
Loose Clothesline| S5 tens=.15 nonl=.8 res=2 inst=.5 damp=.4 mat=5 M1 level=-16 rate=1.7 dens=.6 size=.3 mat=5 tune=-5 rt:M>S:i:.5 S5 body=.7 bsize=.7 F4 level=-22 atk=.3 speed=.2 rev=.25
Coil Reverb Kick| S1 tune=-12 res=5 disp=.9 B0 level=-6 tune=-19 res=.5 rt:B>S:c:.6 trig=0
Egg Slicer| S4 mat=0 tune=19 res=1.2 disp=.35 exc=.8 damp=.05 V mode=4 chord=6 spread=.7 I5 level=-20 mat=0 dec=.2 tune=19 var=.5 S4 body=.8 bsize=.2 R2 trig=0 level=-16 tune=19 res=2 rt:S>R:r:.4 rev=.3
Suspension Bass| S4 tune=-24 res=5 disp=.3 nonl=.35 damp=.35 mat=1 X sat=1 satdrv=.35 sattype=0 S4 body=.7 bsize=1 B0 level=-9 tune=-24 res=.8 exc=.6 mat=6 rt:S>B:c:.4 F2 level=-20 tune=-12 speed=.4 res=.4 atk=.02 ring=.2 ms:E1>fx.satdrv:.25 O e1d=.4
Elastic Lead| S4 res=2.5 nonl=.3 V mode=2 glide=.12 X dlymix=.7 S4 dly=.3 disp=.1 inst=.12 lrate=5.5 ldepth=.12
Trampoline| S3 tune=-10 res=1.6 nonl=1 disp=.6 M3 level=-60 rate=3 dens=0 rt:M>S:i:.7
Bow the Cable| S5 trig=0 res=6 disp=.4 tune=-12 F2 level=-14 speed=.5 pres=.6 rt:F>S:c:.75 rev=.3
Garage Door| S1 tune=-19 res=3 inst=.6 nonl=.5 F0 level=-13 rough=.8 speed=.3 tune=-12 rt:F>S:n:.6 rt:S>F:c:.3
Mattress| S0 tune=-15 V mode=3 uni=5 detune=45 spread=.9 S0 disp=.8 res=1.2 damp=.6 mat=5.5
Tension Pad| S1 trig=0 res=10 disp=.35 R5 exc=.8 level=-14 atk=.8 mat=2 rt:R>S:r:.7 S1 rev=.5 ring=1 X revtype=1
Ukulele Spring| S4 mat=5.8 res=1.1 disp=.2 damp=.45 tune=0 exc=.6 I6 level=-20 dec=.1
Sproing Arp| S2 res=1.5 disp=.6 tune=0 Q run=2 keys=0 ln1:S:x.xx.xx.x.xx.xx.:10 pt1:0,7,12,3,7,15,10 S2 body=.75 bsize=.5 R4 trig=0 level=-10 mat=4 res=1.5 rt:S>R:i:.4 M4 trig=0 level=-16 rate=8 size=.1 rt:S>M:i:.3 S2 dly=.3 rev=.25 X dlydiv=6 ms:R1>spr.disp:.4
Clock Spring Unwinding| S3 res=2 tune=12 disp=.8 ms:E1>spr.tens:-.6 O e1d=2 e1a=.001 e1s=0 S3 dly=.35 X dlytime=.09 dlysync=0 dlyfb=.65
Wire in Wind| S5 trig=0 res=9 tune=0 F3 level=-60 rough=.7 speed=.5 inst=.7 rt:F>S:c:.55 ms:R2>fric.speed:.4 S5 rev=.4 X szmove=.4
Tesla Coil| S0 mat=0 disp=.9 inst=.9 nonl=.7 res=3 rt:S>S:k:.6 X sat=1 satdrv=.6 sattype=2 sattone=.8)BANK"
R"BANK(
#Glass & Ceramic
Wine Glass| F1 mat=3 level=-21 speed=.4 pres=.4 tune=12 atk=.5 res=3 R0 mat=3 tune=12 exc=1 atk=.5 res=9 bright=.2 inst=.05 harm=.2 rev=.35 X revtype=1
Glass Harmonica| R0 mat=3 exc=.9 atk=.18 res=6 bright=.3 inh=.45 V spread=.6 R0 rev=.4 lrate=4.8 ldepth=.05 X revtype=1 revdec=3.5
Tea Cup| I7 mat=4 hard=.75 mass=.1 dec=3 tune=12 noise=.15 I7 body=.7 bsize=.15 noise=.35 var=.4 R4 level=-12 mat=4 tune=19 res=.8 M3 level=-15 mat=4 size=.05 rate=7 dens=.1 tune=19 damp=.6 rev=.3 X revdec=1.1
Broken Bottles| I5 mat=3 hard=1 dec=1.6 inh=.7 var=1 tune=19 noise=.5 M4 mat=3 rate=8 size=.05 damp=.6 dens=.7 rand=1 tune=17 level=-11
Crystal Bells| R0 mat=3 bright=.75 res=10 tune=12 geo=.45 harm=.65 rev=.3 dly=.2 X revtype=1 M2 level=-19 mat=3 rate=5 dens=.7 size=0 tune=24 damp=.4 F1 level=-24 mat=3 tune=12 atk=1 speed=.5 res=3 rt:F>R:c:.3 R0 body=.35 inst=.12 ms:L2>reso.geo:.3
Porcelain Steps| R4 mat=4 res=7 tune=12 bright=.75 harm=.6 pos=.6 dly=.25 X dlydiv=7 I7 level=-12 mat=4 dec=.3 noise=.6 tune=24 var=.5 R4 body=.6 bsize=.2 rev=.35 M3 trig=0 level=-60 X revtype=1 revdec=2.5 dlyfb=.5
Fingernail on Pane| F1 mat=3 speed=.7 pres=.75 res=.8 inst=.35 tune=12 noise=.2 B2 trig=0 level=-8 mat=3 tune=0 thick=.9 res=1 rt:F>B:c:.6:.3 F1 body=.6 bsize=.7 rough=.5 rev=.25 ms:R1>fric.speed:.3
Glass Marimba| R3 mat=3 tune=12 res=5 bright=.6 harm=.6 I7 mat=3 level=-10 dec=1 rev=.15
Clay Pot| I7 mat=4.7 dec=2 hard=.45 mass=.4 tune=-9 res=.8 noise=.3 B4 level=-12 tune=-14 res=.5 mat=5
Icicle Field| R0 mat=3.2 tune=24 bright=.9 res=4 harm=.8 V mode=4 chord=5 spread=1 R0 dly=.4 rev=.4 level=-10 X dlydiv=6 dlyfb=.6
Vacuum Tube| R2 mat=3 exc=.6 res=3 inh=.15 bright=.6 atk=.02 X sat=1 satdrv=.4 sattype=3 F1 level=-15 mat=3 tune=12 speed=.7 res=1 atk=.05 noise=.6 rt:F>R:n:.35 R2 body=.6 inst=.2 rev=.3 X revtype=1 revdec=2
Ceramic Rotor| M2 mat=4 rate=6 dens=.6 rot=.7 size=.3 damp=.45 tune=5 space=.9 R4 trig=0 level=-9 mat=4 tune=-7 res=2 rt:M>R:i:.45 F3 level=-20 mat=4 speed=.6 res=.3 M2 body=.6 fric=.5 rev=.3
Light Bulb| I7 mat=3 mass=0 hard=.5 dec=1.2 tune=24 noise=.02 res=.9 level=-4 R0 level=-16 tune=24 res=2 mat=3
Greenhouse Rain| M0 mat=3 trig=0 level=-10 M4 mat=3 rate=6 dens=1 rand=.9 size=.02 damp=.5 det=0 tune=19 trig=1 rev=.45 X revtype=1 ms:R1>mot.mat:.15
Bowed Porcelain| F1 mat=4 speed=.35 pres=.5 res=3 tune=0 R4 trig=0 mat=4 res=8 level=-8 rt:F>R:r:.6 rev=.3
Glass Bass| R0 mat=3 tune=-24 res=8 bright=.55 harm=.6 X sat=1 satdrv=.3 S4 level=-15 tune=-24 res=1.5 mat=3
Snow Globe| R4 mat=3 tune=24 res=5 bright=.5 level=-9 Q run=2 keys=1 gen=1 gdens=.5 gvar=.7 gseed=42 ln1:R:x...............:7 R4 dly=.35 rev=.4 X revtype=1
Tile Percussion| I7 mat=4.3 hard=.9 mass=.25 dec=.5 var=.4 tune=0 noise=.5 damp=.4 I7 body=.8 bsize=.5 B4 level=-7 mat=5 tune=-15 res=.3 exc=.7 noise=.6 M4 level=-14 rate=16 mat=4 size=.05 dens=.4 damp=.8 tune=12 rev=.2 X revdec=.9
Sand on Glass| F3 mat=3 rough=.8 grain=.8 speed=.4 noise=.8 res=1.8 R0 trig=0 mat=3 res=6 level=-7 rt:F>R:c:.5 rev=.25
Fused Quartz| R0 mat=2.7 inh=.8 res=14 geo=.9 bright=.6 inst=.15 rt:R>R:c:.45 X sp=1 spinh=.5 sppk=.7 spharm=.5)BANK"
R"BANK(
#Cinematic Textures
Tectonic Shift| T debris=1.00 dsize=0.6 plate=.42 casc=.8 rough=.6 strain=.45 ground=1.00 gdec=6 struct=.6 ssize=.75 sdec=8 stone=.35 drift=.55 drate=.1 weight=.75 dens=0.33 F4 tune=-12 speed=.12 pres=.8 rough=.9 grain=.12 level=-10.5 atk=1 res=2 mat=1 fault=.9 I3 tune=-12 mat=.5 mass=1 hard=.55 dec=5 level=-1.4 fault=.8 noise=.7 var=.8 bsize=1 B1 trig=0 tune=-12 diam=1 mat=0 res=12 inst=.8 level=-8.0 fault=.6 rt:F>B:c:.7 rt:I>B:c:.5 X revtype=2 revdec=7 revdamp=.6
Hull Under Pressure| T debris=1.00 dsize=0.35 plate=.3 casc=.65 rough=.7 strain=.85 ground=1.00 gdec=7 struct=.85 ssize=.8 sdec=10 stone=.6 drift=.6 drate=.08 weight=.6 dens=0.33 F2 tune=-12 speed=.1 pres=.85 inst=.6 res=6 atk=1.4 mat=.2 level=-1.5 fault=1 R1 trig=0 tune=-12 mat=.3 res=14 geo=.8 level=6.7 fault=.45 rt:F>R:r:.6:.35 S5 trig=0 tune=-12 res=10 inst=.6 level=4.1 fault=.6 rt:F>S:c:.5:.4 X revtype=1 revdec=8
Continental Drift| T debris=1.00 dsize=0.9 plate=.22 casc=.92 rough=.35 strain=.7 ground=1.00 gdec=11 struct=.7 ssize=1 sdec=14 stone=.2 drift=.8 drate=.05 weight=.9 dens=0.41 F0 tune=-19 speed=.08 pres=1 rough=.6 grain=0 atk=2.5 res=8 level=-15.6 fault=1 B0 trig=0 tune=-12 res=5 mat=1 level=-2.4 fault=.9 F0 body=.6 bsize=1 rt:F>B:c:.7 X revtype=1 revdec=12 revdamp=.7
Subduction| T debris=1.00 dsize=0.7 plate=.5 casc=.75 rough=.8 strain=.6 ground=1.00 gdec=5 struct=.5 ssize=.9 sdec=6 stone=.3 drift=.6 drate=.15 weight=1 dens=0.44 M0 tune=-12 mat=.5 rate=2.5 dens=.9 size=1 mass=1 rand=.7 det=0 fric=.8 level=-9.9 fault=.8 F3 tune=-12 rough=1 grain=.25 speed=.25 pres=.7 atk=.8 level=-15.3 fault=1 mat=4 I4 trig=0 tune=-7 dec=2 hard=.5 mass=1 level=3.6 fault=.9 X sat=1 satmix=.5 satdrv=0.16 sattone=.45 revtype=2 revdec=5
Mine Collapse| T debris=0.92 dsize=0.6 plate=.62 casc=.9 rough=1 strain=.25 ground=1.00 gdec=3.5 struct=.45 ssize=.65 sdec=4 stone=.4 drift=.4 drate=.3 weight=.85 dens=0.36 I3 mat=4.4 tune=-7 mass=1 hard=.6 dec=1.6 var=1 noise=1 level=-4.8 fault=1 M3 trig=0 mat=4.5 tune=0 rate=2.5 dens=1 size=.8 rand=1 det=0 damp=.6 level=11.6 fault=1 F3 trig=0 rough=1 noise=1 tune=-5 grain=.6 level=-22.8 fault=1 rt:I>F:i:.6 X revtype=1 revdec=4
Magma Chamber| T debris=1.00 dsize=0.85 plate=.38 casc=.7 rough=.4 strain=.5 ground=1.00 gdec=9 struct=.75 ssize=.9 sdec=12 stone=.15 drift=.9 drate=.12 weight=1 dens=0.44 B3 etype=3 tune=-12 exc=.8 res=6 inst=.7 atk=2 noise=.2 mat=2 level=5.4 fault=1 R5 trig=0 tune=-12 mat=2 res=9 geo=.9 level=-2.1 fault=.6 rt:B>R:f:.5:.5 X sat=1 satmix=.5 satdrv=0.20 sattone=.35 revtype=1 revdec=9 ms:RU>fx.satdrv:.35
Iron Lithosphere| T debris=1.00 dsize=0.3 plate=.45 casc=.6 rough=.6 strain=.65 ground=1.00 gdec=5 struct=.8 ssize=.55 sdec=9 stone=.75 drift=.6 drate=.1 weight=.7 dens=0.33 I0 tune=-12 mat=0 mass=.9 hard=.8 dec=9 inh=.4 var=.9 level=-7.5 fault=.9 S1 trig=0 tune=-17 res=12 disp=.9 inst=.7 nonl=.5 level=3.7 fault=.8 rt:I>S:c:.6:.5:.2 F5 tune=-12 speed=.12 pres=.7 atk=1.5 level=-16.3 fault=1 X revtype=2 revdec=7
Glacier Calving| T debris=1.00 dsize=0.35 plate=.33 casc=.88 rough=.7 strain=.5 ground=1.00 gdec=6 struct=.6 ssize=.85 sdec=9 stone=.8 drift=.5 drate=.08 weight=.7 dens=0.30 I5 mat=3 tune=-2 mass=.7 hard=.85 dec=4 var=1 inh=.8 noise=.7 level=-3.0 fault=1 S1 trig=0 mat=3 tune=-12 disp=1 res=9 inst=.6 level=-0.1 fault=1 F1 mat=3.2 tune=-12 speed=.1 pres=.8 atk=2 res=5 inst=.6 level=3.8 fault=.9 rt:I>S:i:.6 X revtype=1 revdec=11
Dam Under Load| T debris=1.00 dsize=0.6 plate=.28 casc=.72 rough=.55 strain=1 ground=1.00 gdec=8 struct=.9 ssize=.7 sdec=11 stone=.4 drift=.5 drate=.06 weight=.8 dens=0.39 F4 mat=4.5 tune=-17 speed=.09 pres=1 rough=.7 grain=.2 atk=1.5 res=3 level=-6.2 fault=1 I4 trig=0 tune=-12 mat=1 mass=1 hard=.35 dec=6 level=4.4 fault=.8 rt:F>I:c:.6:.4 X revtype=1 revdec=7
Engine of the Earth| T debris=1.00 dsize=0.5 plate=.48 casc=.65 rough=.3 strain=.4 ground=1.00 gdec=3 struct=.6 ssize=.6 sdec=5 stone=.5 drift=.6 drate=.12 weight=.9 dens=0.41 M5 tune=-12 mat=.4 rate=3 dens=1 size=.9 mass=1 rot=.8 fric=.7 rand=.35 damp=.4 level=2.7 fault=.6 F0 tune=-12 speed=.2 pres=.7 lrate=.75 ldepth=.9 ldest=1 atk=1 level=-14.2 fault=.9 B0 trig=0 tune=-12 res=2 mat=2 level=-1.7 fault=.5 rt:M>B:i:.8 X sat=1 satmix=.5 satdrv=0.18 sattone=.4 revtype=2 revdec=4
Cargo Hold| T debris=1.00 dsize=0.3 plate=.4 casc=.6 rough=.8 strain=.55 ground=1.00 gdec=4 struct=.8 ssize=.65 sdec=7 stone=.55 drift=.7 drate=.15 weight=.7 dens=0.36 M1 tune=-12 mat=.3 rate=.6 dens=.6 size=1 mass=1 rand=.6 det=0 damp=.15 level=-2.0 fault=.8 S5 trig=0 tune=-12 res=8 inst=.5 level=-5.9 fault=.9 rt:M>S:i:.7 F2 tune=0 speed=.12 pres=.7 lrate=.3 ldepth=1 ldest=1 atk=1 level=-5.1 fault=.8 X revtype=2 revdec=6
Monolith| T debris=1.00 dsize=0.75 plate=.18 casc=.95 rough=.2 strain=.35 ground=1.00 gdec=14 struct=.7 ssize=.95 sdec=16 stone=.35 drift=.7 drate=.05 weight=1 dens=0.44 I0 tune=-17 mat=.6 mass=1 hard=.5 dec=16 level=-7.3 fault=.9 R1 tune=-12 mat=.4 exc=.6 atk=3 res=20 geo=1 bright=.4 inst=.4 level=-4.4 fault=.8 rt:I>R:c:.6 X revtype=3 revdec=12 revmix=.7
Aftershocks| T debris=0.89 dsize=0.5 plate=.75 casc=.78 rough=.9 strain=.35 ground=1.00 gdec=2.5 struct=.5 ssize=.5 sdec=4 stone=.45 drift=.5 drate=.4 weight=1 dens=0.39 I2 mat=.3 tune=-19 mass=1 hard=.7 dec=4 inh=.7 var=1 level=-9.4 fault=1 B1 trig=0 mat=0 tune=-12 res=5 inst=1 level=-23.1 fault=.9 M4 trig=0 tune=-7 mat=0 rate=5 size=.9 dens=.6 damp=.5 level=5.0 fault=1 X sat=1 satmix=.5 satdrv=0.16 revtype=1 revdec=3.5
Deep Bore| T debris=1.00 dsize=0.4 plate=.55 casc=.55 rough=.4 strain=.8 ground=1.00 gdec=3 struct=.65 ssize=.45 sdec=5 stone=.5 drift=.6 drate=.2 weight=.9 dens=0.44 F5 tune=-12 speed=.35 pres=.9 grain=.15 rough=.8 atk=.8 res=1 level=-20.7 fault=1 M2 tune=-12 mat=.2 rate=7 dens=.8 rot=.8 size=.9 mass=1 fric=1 damp=.5 level=-5.3 fault=.7 rt:F>M:c:.5 X sat=1 satmix=.5 satdrv=0.23 sattone=.4 revtype=2 revdec=4
Weight of the Mountain| T debris=1.00 dsize=0.8 plate=.25 casc=.85 rough=.5 strain=.9 ground=1.00 gdec=10 struct=.95 ssize=1 sdec=13 stone=.3 drift=.8 drate=.07 weight=1 dens=0.47 F4 tune=-19 mat=1 speed=.07 pres=1 grain=.05 rough=.8 atk=2 res=5 level=-7.9 fault=1 S1 trig=0 tune=-12 len=.8 res=14 mass=.8 inst=.8 level=0.9 fault=.9 I3 trig=0 tune=-12 mat=4 mass=1 dec=2 noise=1 level=5.1 fault=.8 rt:F>S:f:.6:.5 X revtype=1 revdec=9 revdamp=.65
Rift Opening| T debris=1.00 dsize=0.5 plate=.35 casc=.8 rough=.6 strain=1 ground=1.00 gdec=7 struct=.7 ssize=.85 sdec=9 stone=.55 drift=.6 drate=.1 weight=.85 dens=0.39 B1 etype=3 tune=-12 mat=.2 diam=1 exc=.8 inst=1 res=12 atk=2.5 level=0.5 fault=.8 F0 tune=-7 speed=.2 pres=.8 atk=1.5 level=-14.0 fault=1 rt:B>F:f:.5:.4 X revtype=2 revdec=8
Abandoned Factory| M5 rate=1.4 dens=.8 rand=.5 tune=-14 size=.7 rev=.6 F0 level=-20 speed=.1 atk=2 tune=-19 rev=.4 X revtype=2 revdec=6
Frozen Lake| S1 tune=-5 disp=1 res=8 inst=.3 mat=3 exc=.7 rev=.6 dly=.3 X revtype=1 revdec=9 dlydiv=4 dlyfb=.55 F1 level=-20 mat=3 tune=-17 speed=.15 res=6 atk=1.5 inst=.6 rt:F>S:c:.4 R0 trig=0 level=-12 mat=3 res=8 rt:S>R:c:.4 S1 body=.3
Ghost Orchestra| R5 exc=1 atk=1.8 res=4 bright=.35 inst=.35 mat=1 V mode=3 uni=6 detune=18 spread=1 R5 rev=.6 X revtype=1 revdec=7
Pendulum Hall| M1 rate=.9 dens=.3 size=.9 tune=-12 mat=1 damp=.05 space=.9 rev=.5 X revtype=1 revdec=8 R1 trig=0 level=-9 mat=1 tune=-24 res=14 rt:M>R:i:.5 F2 level=-21 tune=-12 speed=.15 atk=1.5 res=4 lrate=.45 ldepth=.8 ldest=1 M1 body=.5 bsize=1
Rust Choir| F2 V mode=4 chord=7 spread=1 F2 atk=1 speed=.35 res=3 inst=.4 rev=.55 X revtype=1 revdec=6
Dust Devil| F3 rough=1 noise=1 speed=.6 inst=.9 atk=.8 grain=.7 tune=0 M0 level=-12 rate=8 dens=1 size=.1 X szmove=.8 szrate=.7 F3 rev=.3
Subway Breath| B3 etype=3 exc=.8 tune=-24 res=5 noise=.3 atk=1.5 inst=.5 F0 level=-22 speed=.8 tune=12 atk=3 rt:F>B:n:.4 B3 rev=.5 X revtype=1
Cathedral of Springs| S1 V mode=4 chord=1 S1 res=9 disp=.7 rev=.7 X revtype=2 revdec=9 revmix=1
Magnetic Storm| F5 speed=.5 inst=.8 tune=-12 atk=.7 S0 trig=0 level=-6 res=4 inst=.8 rt:F>S:f:.6:.6 rev=.4 ms:R1>fric.speed:.5 ms:R2>fric.grain:.5 X szmove=.6
Clockwork Night| M5 sync=1 div=7 dens=1 tune=12 size=.1 mat=1 rot=.7 rev=.5 R1 level=-15 exc=.7 atk=2 tune=-12 res=12 X revtype=1
Dead Radio| F5 noise=.9 grain=1 speed=.25 level=-10 atk=.5 damp=.7 R2 trig=0 res=1.5 exc=0 rt:F>R:n:.6 ms:SH>fric.pres:.5 ms:R1>reso.size:.5 X sat=1 satdrv=.6 sattype=2 sattone=.45
Grinding Plates| T judder=1 jtone=.2 jrate=7.4 plate=.56 casc=.5 rough=.5 strain=.35 ground=.5 gdec=.7 debris=.1 dsize=.7 struct=.2 ssize=.6 sdec=1.4 stone=.35 drift=.4 drate=.1 weight=.7 dens=.3 I3 trig=0 tune=-12 mat=4 mass=1 hard=.12 dec=.35 noise=.15 level=-17 fault=.9 F4 tune=-12 mat=1.5 speed=.1 pres=.6 rough=.35 grain=.2 res=.35 atk=.6 level=-21 fault=1 B0 trig=0 tune=-12 mat=5 res=.5 level=-17 fault=.9 X revtype=1 revdec=3.5 revdamp=.6
Locked Giant| T jhold=1 judder=1 jtone=.15 jrate=3 plate=.45 casc=.7 rough=.6 strain=.6 ground=1 gdec=2.5 debris=.15 dsize=.85 struct=.55 ssize=.85 sdec=5 stone=.4 drift=.5 drate=.08 weight=.8 dens=.35 I4 trig=0 tune=-12 mat=.5 mass=1 hard=.15 dec=1.2 level=-13 fault=.9 S1 trig=0 tune=-24 res=4 inst=.5 level=-15 fault=.8 F0 tune=-12 speed=.1 pres=.8 res=1 atk=1 level=-17 fault=1 X revtype=2 revdec=5
Teeth of the Fault| T judder=1 jtone=.4 jrate=10.5 plate=.62 casc=.5 rough=.7 strain=.5 ground=.8 gdec=.7 debris=.25 dsize=.45 struct=.45 ssize=.45 sdec=2.5 stone=.6 drift=.5 drate=.2 weight=.95 dens=.35 I3 trig=0 tune=-12 mat=.2 mass=.8 hard=.4 dec=.5 var=.7 level=-13 fault=.9 F5 tune=-12 speed=.2 pres=.8 res=.4 grain=.2 atk=.5 level=-17 fault=1 X revtype=2 revdec=2.5
)BANK"
R"BANK(Grinding Plates Gritty| T jchar=1 judder=1 jrate=7.4 plate=.56 casc=.5 rough=.5 strain=.35 ground=.68 gdec=.7 debris=.22 dsize=.7 struct=.2 ssize=.6 sdec=1.4 stone=.35 drift=.4 drate=.1 weight=.9 dens=.3 I3 trig=0 tune=-12 mat=4 mass=1 hard=.4 dec=.35 noise=.8 level=-17 fault=.9 F4 tune=-12 mat=1.5 speed=.12 pres=.7 rough=.8 grain=.2 res=.35 atk=.6 level=-21 fault=1 B0 trig=0 tune=-12 mat=5 res=.5 level=-17 fault=.9 X revtype=1 revdec=3.5 revdamp=.6
Locked Giant Gritty| T jchar=1 judder=1 jrate=4.6 plate=.45 casc=.7 rough=.6 strain=.6 ground=1 gdec=2.5 debris=.3 dsize=.85 struct=.55 ssize=.85 sdec=5 stone=.4 drift=.5 drate=.08 weight=1 dens=.35 I4 trig=0 tune=-12 mat=.5 mass=1 hard=.45 dec=1.2 level=-13 fault=.9 S1 trig=0 tune=-24 res=4 inst=.5 level=-15 fault=.8 F0 tune=-12 speed=.1 pres=.8 res=1 atk=1 level=-17 fault=1 X revtype=2 revdec=5
Teeth of the Fault Gritty| T jchar=1 judder=1 jrate=10.5 plate=.62 casc=.5 rough=.7 strain=.5 ground=.8 gdec=.7 debris=.35 dsize=.45 struct=.45 ssize=.45 sdec=2.5 stone=.6 drift=.5 drate=.2 weight=.95 dens=.35 I3 trig=0 tune=-12 mat=.2 mass=.8 hard=.65 dec=.5 var=.7 level=-13 fault=.9 F5 tune=-12 speed=.2 pres=.8 res=.4 grain=.2 atk=.5 level=-17 fault=1 X revtype=2 revdec=2.5
Grinding Plates Raw| T jchar=2 judder=1 jrate=7.4 plate=.56 casc=.5 rough=.5 strain=.35 ground=.5 gdec=.45 debris=.35 dsize=.7 struct=.2 ssize=.6 sdec=1.4 stone=.35 drift=.4 drate=.1 weight=.7 dens=.3 I3 trig=0 tune=-12 mat=4 mass=1 hard=.4 dec=.35 noise=.8 level=-17 fault=.9 F4 tune=-12 mat=1.5 speed=.12 pres=.7 rough=.8 grain=.2 res=.35 atk=.6 level=-21 fault=1 B0 trig=0 tune=-12 mat=5 res=.5 level=-17 fault=.9 X revtype=1 revdec=3.5 revdamp=.6
Locked Giant Raw| T jchar=2 judder=1 jrate=4.6 plate=.45 casc=.7 rough=.6 strain=.6 ground=1 gdec=2.5 debris=.5 dsize=.85 struct=.55 ssize=.85 sdec=5 stone=.4 drift=.5 drate=.08 weight=.9 dens=.35 I4 trig=0 tune=-12 mat=.5 mass=1 hard=.45 dec=1.2 level=-13 fault=.9 S1 trig=0 tune=-24 res=4 inst=.5 level=-15 fault=.8 F0 tune=-12 speed=.1 pres=.8 res=1 atk=1 level=-17 fault=1 X revtype=2 revdec=5
Teeth of the Fault Raw| T jchar=2 judder=1 jrate=10.5 plate=.62 casc=.5 rough=.7 strain=.5 ground=.75 gdec=.7 debris=.6 dsize=.45 struct=.45 ssize=.45 sdec=2.5 stone=.6 drift=.5 drate=.2 weight=.75 dens=.35 I3 trig=0 tune=-12 mat=.2 mass=.8 hard=.65 dec=.5 var=.7 level=-13 fault=.9 F5 tune=-12 speed=.2 pres=.8 res=.4 grain=.2 atk=.5 level=-17 fault=1 X revtype=2 revdec=2.5
Hull Under Pressure Classic| F2 tune=-24 speed=.12 pres=.8 inst=.6 res=6 atk=1.2 rev=.5 rt:F>R:r:.5 R1 trig=0 tune=-12 res=12 level=-10 X revtype=2 revdec=7
Tectonic Shift Classic| B1 trig=0 diam=1 tune=-24 res=14 inst=.7 F4 tune=-24 speed=.15 rough=.9 grain=.1 level=-13 atk=1.5 rt:F>B:c:.8 B1 rev=.4 X revtype=3
Monolith Classic| R4 tune=-24 mat=.2 exc=.8 atk=.9 res=20 bright=.55 geo=.8 B1 trig=0 level=-10 tune=-24 res=10 rt:R>B:c:.5:0:.3 X sat=1 satdrv=.3
Falling Satellites| M3 mat=.6 rate=1.2 grav=.8 dens=.8 size=.4 tune=7 damp=.1 det=0 rand=.7 rev=.5 dly=.35 X dlyfb=.7 dlydiv=3 ms:E1>pitch:-.5 O e1a=3 e1s=1 S5 trig=0 level=-11 tune=-12 res=7 disp=.8 rt:M>S:i:.5 F0 level=-22 speed=.3 atk=2 tune=7 inst=.8 rev=.5
Infinite Bronze| R1 mat=1 exc=.3 res=25 bright=.3 rev=.8 tune=-12 X revtype=3 revdec=20 revmix=1 F2 level=-19 mat=1 tune=-12 speed=.2 atk=3 res=6 rt:F>R:c:.4 I2 level=-13 mat=1 tune=-24 dec=14 B1 trig=0 level=-14 mat=1 res=12 rt:R>B:c:.4 ms:L2>reso.harm:.3 O l2rate=.07
Slow Collapse| M3 rate=.7 dens=1 size=.95 mass=.9 tune=-12 mat=3.5 rand=.8 det=0 B1 trig=0 res=6 tune=-12 level=-7 rt:M>B:i:.7 rev=.4 X revtype=1
Undertow| B0 etype=3 tune=-28 exc=1 res=4 atk=2 noise=0 inst=.2 R1 level=-12 tune=-12 exc=.6 atk=3 res=15 mat=1 ms:L2>mem.tens:.25 rev=.4
Signal from the Deep| R2 tune=-12 exc=.7 res=5 mat=1 atk=.3 lrate=.4 ldepth=.5 ldest=1 dly=.6 rev=.5 X dlydiv=3 dlyfb=.75 dlyres=.7 revtype=1 S3 trig=0 level=-9 tune=-12 res=5 rt:R>S:f:.5 M2 level=-19 rate=2 dens=.6 size=.8 tune=-12 rt:M>R:i:.3 ms:R2>reso.tune:.015 R2 bright=.6 geo=.5
Glacier Calving Classic| I0 mat=3.3 inh=.8 tune=-22 mass=1 hard=.3 dec=6 B1 mat=3.5 tune=-20 res=8 inst=.9 diam=1 level=-8 rt:I>B:c:.7 rev=.5 X revtype=1 revdec=8
Breathing Metal| R5 mat=.5 exc=1 atk=1 tune=-12 res=3 bright=.8 rev=.4 ms:L1>reso.exc:.4 ms:L1>reso.bright:.35 O l1rate=.18 X szwid=1.6 F3 level=-14 mat=1 atk=1 noise=1 speed=.4 rough=.7 rt:F>R:n:.35 B1 trig=0 level=-13 tune=-12 res=6 rt:R>B:c:.4 ms:L1>fric.speed:.4
Ritual Circle| B0 tune=-15 res=1.8 mat=5.5 Q run=2 keys=1 ln1:B:X..o..x...o.x.o.:10 ln2:R:x.......:7 pt2:0,7 R1 mat=1 res=10 exc=.2 trig=0 level=-9 rev=.5 B0 rev=.35 X revtype=1 revdec=5
Shattered Horizon| I5 mat=3 dec=5 inh=1 var=.8 tune=5 rev=.8 S3 level=-9 res=5 tune=7 rt:I>S:n:.6 X revtype=3 revdec=12 dlyfb=.7
Oxide Drift| F1 mat=1 speed=.2 atk=2.5 res=8 tune=-12 pres=.4 inst=.5 V mode=3 uni=4 detune=30 spread=1 F1 rev=.6 X revtype=1 revdec=10 sp=1 sppk=.6
Elevator Shaft| S5 tune=-29 res=12 tens=.4 nonl=.6 exc=1 M0 level=-14 rate=1.5 size=.9 tune=-12 rt:M>S:i:.4 rev=.55 X revtype=2
Aurora Engine| R0 exc=.9 atk=2 res=8 mat=2.5 tune=12 level=-11 rev=.6 S4 trig=0 res=8 level=-9 rt:R>S:r:.6:.2 ms:L1>reso.geo:.5 ms:L2>spr.tens:.08 X revtype=1 szmove=.5
Iron Lung| B2 etype=3 tune=-17 exc=.9 res=3 lrate=.35 ldepth=.9 ldest=1 atk=.8 mat=.3 F2 level=-18 speed=.1 lrate=.35 ldepth=.9 ldest=1 atk=.8 tune=-12 rev=.4
Vault Opening| F0 speed=.18 pres=.9 tune=-20 rough=.6 atk=.6 grain=.15 I3 trig=1 level=-5 tune=-19 mass=1 dec=5 hard=.6 rt:I>F:c:.4 rev=.5 X revtype=2 revdec=5
Weightless| R1 mat=2.2 exc=.6 atk=1.2 res=16 bright=.3 geo=.6 tune=0 P grav=.05 M1 level=-14 rate=.6 size=.5 tune=12 dens=0 damp=0 X revtype=1 revdec=8 R1 rev=.6 dly=.3
Black Sand| F3 tune=-24 rough=1 grain=.3 speed=.3 atk=1 area=.8 level=-5 B0 trig=0 tune=-24 res=3 level=-3 rt:F>B:c:.8 X sat=1 satdrv=.35 rev=1 F3 rev=.3)BANK"
R"BANK(
#Rhythmic Machines
Assembly Line| M5 sync=1 div=10 dens=1 mat=0 size=.35 tune=-5 damp=.5 I4 trig=0 level=-8 tune=-5 dec=.3 rt:M>I:i:.5 F0 level=-18 speed=.3 res=.3 lrate=4 ldepth=1 ldest=1 M5 body=.7 bsize=.6 fric=.5 X sat=1 satdrv=.3 revdec=1.2
Printing Press| M5 sync=1 div=10 dens=.6 tune=-12 mass=.8 size=.5 fric=.6 damp=.6 I4 trig=0 dec=.4 tune=-12 level=-8 rt:M>I:i:.6
Sixteen Pistons| I4 tune=-7 dec=.35 hard=.5 mass=.6 Q run=2 keys=0 ln1:I:X.xoX.xoX.xxXox3:10 ln2:B:X...X...X...X...:10 B0 tune=-17 trig=0 res=.6 pt1:0,0,5,0,0,0,7
Polymeter Foundry| I1 trig=0 dec=.5 tune=5 R4 trig=0 mat=4 res=2 tune=0 B2 trig=0 res=.6 tune=-7 Q run=2 keys=0 ln1:I:x..x.:10 ln2:R:x.xx..x:10 ln3:B:X..:10 pt2:0,7,3,10
Gamelan Automaton| R1 mat=1 res=5 bright=.6 geo=.4 trig=0 Q run=2 keys=0 ln1:R:x.x.x.xxx.x.x.xx:10 ln2:R:X.......:7 pt1:0,2,7,8,12,7,2 pt2:-12 V max=16 R1 body=.55 bsize=.7 bright=.7 rev=.35 I2 trig=0 level=-11 mat=1 dec=1.5 hard=.6 noise=.4 rt:R>I:i:.5 B1 trig=0 level=-9 mat=1 tune=-12 res=5 ln3:B:X...............:7 S5 trig=0 level=-14 res=4 rt:R>S:r:.5 X revtype=1 revdec=2.5
Bouncing Bearings| M3 sync=1 div=4 dens=.6 size=.1 tune=12 mat=0 damp=.4 space=1 dly=.3 X dlydiv=6 R3 trig=0 level=-11 mat=0 tune=12 res=2 rt:M>R:i:.35 B2 trig=0 level=-12 tune=0 res=.6 rt:M>B:k:.7 M3 body=.6 bsize=.5
Tin Techno| I0 mat=2 trig=0 dec=.2 tune=12 noise=.8 B0 trig=0 tune=-20 res=.6 S2 trig=0 res=.4 tune=0 Q run=2 keys=0 ln1:B:X...X...X...X..x:10 ln2:I:..x...x...x...x2:10 ln3:S:x..x..x...x.x...:10 pt3:0,3,0,7,10 X sat=1 satdrv=.3
Swinging Gate| M1 sync=1 div=7 dens=.5 tune=0 size=.5 F0 level=-18 lrate=2 ldepth=.9 ldest=1 speed=.3 rev=.2
Clock Repair| M5 sync=1 div=11 size=0 tune=24 dens=.7 mat=1 damp=.7 level=-6 I7 trig=0 level=-9 mat=3 dec=.8 tune=24 rt:M>I:i:.35 dly=.2
Generative Kiln| R4 mat=4 res=4 trig=0 I7 trig=0 dec=.8 tune=12 B4 trig=0 res=.7 tune=-12 Q run=2 keys=0 gen=1 gdens=.5 gvar=.5 gseed=7 ln1:B:x:10 ln2:R:x:10 ln3:I:x:10
Ratchet Wrench| F5 trig=0 res=.2 level=-3 ring=.1 tune=0 Q run=2 keys=0 ln1:F:4..6..4.8..3.6..:10 pt1:0,-5,0,7 F5 speed=.8 atk=.001
Loom| I6 trig=0 dec=.6 tune=0 I6 hard=.7 R3 trig=0 mat=5 res=3 Q run=2 keys=0 swing=.35 ln1:I:x.ox.ox.ox.ox.oo:10 ln2:R:x..x..x.:10:2 pt2:0,5,7,12
Hammered Sequence| R5 mat=1.5 res=2 trig=0 pos=.1 bright=.7 Q run=2 keys=0 ln1:R:xxxxxxxxxxxxxxxx:10 pt1:0,12,7,0,3,12,10,7,0,12,7,5,3,15,10,7 R5 dly=.25
Train on Joints| M0 sync=1 div=6 dens=.3 size=.8 mass=.9 tune=-17 fric=.5 mat=0 I1 trig=0 level=-9 dec=.4 tune=-12 rt:M>I:i:.5 X revtype=2
Dripping Cellar| R0 trig=0 mat=3.3 res=1.6 tune=5 bright=.6 rev=.5 Q run=2 keys=0 human=.8 ln1:R:?..?.?...?.?..?.:7 ln2:R:....x...?..:10 pt1:0,12,7,19,3 pt2:24,17 X revtype=1 R0 body=.7 bsize=.9 geo=.5 F3 level=-26 speed=.2 noise=1 atk=1 tune=-12 I7 trig=0 level=-12 mat=3.5 dec=.2 tune=12 rt:R>I:i:.4 X revdec=5
Broken Escalator| M5 sync=1 div=8 dens=.8 rand=.4 rot=.8 tune=-7 mat=2 F0 level=-19 speed=.25 tune=-12 lrate=3 ldepth=1 ldest=1 X sat=1 satdrv=.3
Gear Bass| S4 trig=0 tune=-24 res=1.2 disp=.2 nonl=.3 Q run=2 keys=0 ln1:S:x..xx.x.x..x.xx.:10 pt1:0,0,12,0,-2,0,3,5 X sat=1 satdrv=.45 sattype=0 sattone=.5 S4 mat=1
Metronome Choir| R3 trig=0 mat=5 res=1.8 tune=12 Q run=2 keys=0 ln1:R:x....:10 ln2:R:x......:10 ln3:R:x...........:10 ln4:R:x..:7 pt1:0 pt2:7 pt3:12 pt4:-12 V spread=1 R3 body=.85 bsize=.5 I6 trig=0 level=-8 hard=.7 dec=.3 noise=.5 rt:R>I:i:.6 S5 trig=0 level=-15 res=4 rt:R>S:c:.4 R3 rev=.35 X revtype=1
Pneumatic Funk| B3 trig=0 tune=-12 res=.5 mat=6 etype=1 I4 trig=0 dec=.2 tune=0 Q run=2 keys=0 swing=.4 ln1:B:X..x..X..x.X..o.:10 ln2:I:....X..o....X.o3:10 ln3:I:x.x.x.x.x.x.x.x.:10 pt3:24 X tr=1 tratk=.6 trsus=-.4
Marble Run| M0 rate=5 dens=.4 size=.15 mat=3.5 rot=.8 tune=12 space=1 R3 trig=0 mat=5 res=3 level=-8 rt:M>R:i:.5
Typewriter Ensemble| I6 trig=0 mat=0 dec=.08 tune=17 noise=.8 hard=.9 I6 level=-3 Q run=2 keys=0 human=.6 ln1:I:x?xx?x.xx?x?xx.2:10 ln2:R:...............x:10 R0 trig=0 mat=1 res=3 tune=24 level=-10
Reactor Pulse| B0 trig=0 tune=-24 res=1 R1 trig=0 exc=0 res=6 level=-8 tune=0 rt:B>R:r:.7 Q run=2 keys=0 ln1:B:X.....X...:10 X dly=1 dlydiv=6 dlyfb=.6 R1 dly=.5
Spring Loom| S2 trig=0 res=.9 tune=0 S2 disp=.7 I5 trig=0 dec=.2 tune=17 level=-12 Q run=2 keys=0 ln1:S:x.x..x.x:10:2 ln2:I:.x.xx.x:10 pt1:0,5,7,12
Carousel| M2 sync=1 div=7 dens=.85 rand=0 rot=1 size=.35 tune=0 mat=1 damp=.25 space=1 R4 trig=0 mat=1 res=3 level=-9 rt:M>R:i:.45 rev=.25
Factory Reset| I3 trig=0 dec=.6 tune=-5 M4 sync=1 div=10 dens=.6 level=-10 tune=5 damp=.7 F0 trig=0 level=-6 res=.3 tune=-12 Q run=2 keys=0 ln1:I:X..o..X.o.X..o..:10 ln2:F:..4...2...4..3..:10 X sat=1 satdrv=.35 sattype=2)BANK"
R"BANK(
#Experimental
Self-Aware Spring| S0 res=5 inst=.4 R1 res=8 trig=0 rt:S>R:c:.6:.7:.5 rt:R>S:f:.5:.5 rev=.2
Impossible Bell| I2 mat=6 dec=30 inh=1 tune=-12 P damp=0 X sp=1 spinh=1 spharm=.6 sppk=.8 S3 trig=0 level=-10 tune=-12 res=9 inst=.4 rt:I>S:r:.6:.3:.3 F2 trig=0 level=-14 tune=7 res=5 rt:S>F:c:.5 ms:L2>imp.inh:-.3 rev=.4 X revtype=2 revdec=7
Gravity Well| M3 rate=2 dens=1 det=0 rand=.4 mat=1.5 tune=0 ms:E1>phys.grav:.8 ms:E1>pitch:.4 O e1a=4 e1s=1 M3 rev=.3
Melting Point| R1 mat=0 res=10 ms:E1>reso.mat:.9 ms:E1>pitch:-.35 O e1a=3 e1s=1 R1 bright=.6 rev=.3
Feedback Garden| R0 mat=3 res=5 B2 trig=0 res=4 rt:R>B:c:.6:0:.7 rt:B>S:k:.6 S3 trig=0 res=4 rt:S>R:r:.5 rev=.3 X szwid=1.5
Broken Physics| M4 rate=14 dens=1 det=0 rand=1 size=.4 tune=0 P elas=1 grav=1 inst=1 ms:SH>mot.size:.8 ms:SH>mot.mat:.8 O shrate=7 S2 trig=0 level=-9 res=1 nonl=.9 rt:M>S:i:.5 I0 trig=0 level=-14 dec=1 rt:M>I:i:.3 M4 rev=.25
Quantum Marbles| M3 rate=7 dens=1 size=0 det=0 rand=1 tune=12 ms:R1>mot.tune:.45 ms:SH>mot.pan:.9 O r1rate=9 r1smooth=0 shrate=11 M3 dly=.4 X dlysync=0 dlytime=.04 dlyfb=.8 dlyres=.9
Stick-Slip Oscillator| F2 speed=.6 pres=1 res=.3 noise=0 tune=-12 amt=1 atk=.005 ring=.1 V mode=2 glide=.08 X sat=1 satdrv=.5 sattype=1 S4 trig=0 level=-8 tune=-12 res=1.5 mat=1 rt:F>S:c:.6:.2:.3 F2 body=.7 bsize=.8 rev=.15 ms:PR>fric.pres:.3
Material Scanner| R4 res=6 bright=.6 ms:L1>reso.mat:.9:2 ms:L1>imp.mat:.9:2 O l1rate=.3 l1shape=1 I7 level=-9 dec=4 R4 exc=.4
Granular Teeth| F5 grain=0 speed=.15 rough=1 noise=.5 res=.15 tune=12 ms:E1>fric.speed:.6 O e1a=2 e1s=1 X dlysync=0 dlytime=.013 dlyfb=.85 dlyres=.8 F5 dly=.5
Tension Meltdown| S1 res=9 nonl=1 inst=.5 ms:E1>spr.tens:-.9 ms:R1>spr.len:.4 O e1a=2.5 e1s=1 S1 rev=.4 X sat=1 satdrv=.4
Inverse Impact| R5 exc=1 atk=2.5 res=2 mat=1 ring=0 ms:E1>reso.level:.5 O e1a=2 e1s=1 R5 bright=.8 rev=.3 I0 trig=0 level=-6 dec=2 rt:R>I:i:.8
Collider| M4 rate=9 dens=1 mat=0 tune=-7 level=-60 I5 trig=0 dec=2 rt:M>I:i:.7 S0 trig=0 res=3 rt:M>S:k:.7 B1 trig=0 res=4 level=-10 rt:I>B:c:.5 rev=.3
Hysteresis| B1 etype=3 exc=.6 res=6 inst=1 rt:B>B:f:.8 rt:B>F:c:.5:.8 F2 level=-12 speed=.4 tune=7 X szmove=.5 B1 rev=.3
Radio Isotope| M4 rate=5 dens=.8 det=0 rand=1 size=0 tune=24 damp=.95 level=-3 R0 trig=0 res=.4 tune=12 level=-7 mat=3 rt:M>R:i:.6 ms:R1>reso.tune:.5 O r1smooth=0 r1rate=6
Folded Drum| B4 res=2 inh=1 inst=.6 tune=-5 X sat=1 satdrv=.8 sattype=3 sattone=.5 sp=1 spharm=.8 spinh=.8 B4 dly=.3
Time Crystal| R0 mat=3 trig=0 res=3 tune=12 Q run=2 keys=0 ln1:R:x.x.x:10 ln2:R:x.xx.xx:11 ln3:R:x..x.x.x.:8 pt1:0,7 pt2:12,3,15 pt3:-12,-5,2 R0 dly=.3 rev=.3
Bowed Earthquake| F4 tune=-36 speed=.1 pres=1 rough=.5 res=2 inst=.8 level=-2 S1 trig=0 tune=-24 res=6 rt:F>S:c:.7:.4 rt:S>F:c:.4 X sat=1 satdrv=.5
Antigravity Bounce| M3 rate=1 dens=.5 mat=2 tune=5 P grav=0 elas=1 ms:L1>phys.grav:.7:1 O l1rate=.25 l1shape=2 M3 rev=.35 damp=.15
Plasma Sheet| B1 etype=3 exc=.7 inst=1 noise=1 tune=14 res=3 atk=.4 damp=0 X sp=1 spbri=.6 sppk=1 spharm=.7 dly=1 B1 dly=.3 ms:R1>mem.tens:.5
Ouroboros| R2 res=6 trig=1 bright=.5 S5 trig=0 res=6 rt:R>S:r:.7:.4 rt:S>B:c:.6:.4 B3 trig=0 res=3 rt:B>I:k:.6 I2 trig=0 dec=5 level=-10 rt:I>R:c:.6:.6 P damp=.35
Nervous System| S4 res=.6 disp=.3 tune=12 Q run=2 keys=1 gen=1 gdens=.8 gvar=1 gprob=.7 gseed=313 ln1:S:x:12 ln2:F:x:11 F5 trig=0 res=.2 level=-10 ms:SH>spr.disp:.6 X szmove=.6
Slow Glass| R0 mat=3.5 res=20 exc=.5 atk=1 geo=1 inst=.6 lrate=.12 ldepth=.8 ldest=0 V mode=4 chord=4 spread=1 R0 rev=.5 X revtype=3
Mass Extinction| I0 mass=1 dec=5 tune=-12 ms:E1>phys.mass:.9 ms:E1>phys.damp:.5 S3 level=-8 res=4 rt:I>S:f:.7 O e1a=1.5 e1s=1 I0 rev=.3 X sat=1 satdrv=.45 sattype=0
Zero Kelvin| R4 mat=3 res=9 harm=1 inh=1 tune=19 bright=1 level=-12 rev=.7 X revtype=3 revdec=15 sp=1 spbri=.5 P inst=0 F1 level=-24 mat=3 tune=19 atk=2 speed=.6 res=4 rt:F>R:c:.4 M3 level=-22 mat=3 size=0 tune=24 rate=3 dens=.8 det=0 rand=.8 R4 geo=.7 inst=.2)BANK"
R"BANK(
#Hybrid Instruments
Struck and Bowed| R1 exc=.7 atk=.5 res=8 mat=1 I2 level=-10 dec=3 mat=1 rev=.25
Spring Piano| R4 mat=.8 res=4 bright=.5 S0 trig=0 level=-5 res=3 rt:R>S:c:.5 rev=.15
Tuned Machinery| R3 mat=2 res=5 M5 sync=1 div=10 level=-13 tune=12 size=.1 dens=.5 rt:M>R:i:.35
Bell and Bone| I2 mat=1 dec=4 level=-8 I2 hard=.5 R3 mat=5.3 res=5 bright=.6 dly=.15
Rubbed Strings| S4 trig=0 res=5 disp=.15 F2 level=-11 speed=.45 pres=.45 res=1 atk=.06 rt:F>S:c:.7 rev=.25 lrate=5 ldepth=.1
Drumhead Koto| S4 res=2.2 disp=.25 mat=5.2 nonl=.25 B3 trig=0 level=-10 tune=-12 res=.8 rt:S>B:c:.6 dly=.1
Glass Wood Duo| R0 mat=3 res=5 level=-9 tune=7 geo=.6 bright=.7 I6 dec=1 hard=.6 noise=.5 level=-3 tune=-12 B3 trig=0 mat=5 tune=-12 res=.6 level=-9 rt:I>B:k:.6 R0 rev=.3 X szwid=1.3
Prepared Piano| R5 mat=0 res=3 inh=.7 bright=.75 I5 level=-18 dec=.4 var=.6 S2 level=-15 res=.5 nonl=.5 rt:R>I:i:.3
Bronze Pad Hammer| R1 mat=1 exc=.5 atk=1.2 res=10 bright=.35 level=-8 I1 mat=1 dec=3 hard=.3 V spread=.7 R1 rev=.4 X revtype=1
Kinetic Bass| B0 tune=-12 res=1.2 exc=.7 mat=5 S4 tune=-12 res=2 level=-8 disp=.2 X sat=1 satdrv=.3 V mode=1
Metal Reed| R2 exc=1 atk=.02 res=.8 mat=0 bright=.9 harm=.8 ring=.05 F2 level=-16 atk=.02 res=.5 V mode=2 glide=.05 X dlymix=.6 R2 dly=.2 lrate=5 ldepth=.08
Tension Drum Kit| B3 tune=-8 res=.8 inst=.05 S1 trig=0 res=1.5 tune=-12 level=-9 rt:B>S:c:.6 I0 level=-15 dec=.4 noise=.6
Clay Flute| R4 mat=4.5 exc=1 atk=.07 res=1.5 bright=.6 harm=.2 inh=.1 ring=.2 F3 level=-22 atk=.05 speed=.6 noise=1 rev=.25 lrate=5 ldepth=.07
Rolling Chords| V mode=4 chord=6 R4 mat=2 res=4 bright=.45 M0 level=-15 rate=4 dens=.6 size=.2 rt:M>R:i:.3 R4 rev=.2
Cable Cello| S5 trig=0 tune=-12 res=4 disp=.1 damp=.3 F2 tune=-12 level=-12 speed=.35 pres=.65 atk=.12 rt:F>S:c:.65 rt:S>R:c:.4 R3 trig=0 tune=-12 mat=5 res=4 level=-9 rev=.2
Membrane Marimba| R4 mat=5 res=9 bright=.5 level=-8 B0 level=-3 mat=5.5 res=.5 exc=.4 rt:B>R:c:.4 rev=.12
Six Bodies| I1 level=-10 dec=2 S0 level=-12 res=2 F1 level=-18 atk=.4 R1 level=-8 res=6 mat=1 B4 level=-10 tune=-12 M3 level=-14 rate=4 size=.2 rt:I>R:i:.3 rt:M>B:i:.3
Copper Keys| R5 mat=1.2 res=3.5 bright=.75 inh=.7 harm=.7 pos=.2 I4 level=-9 dec=.4 hard=.6 X sat=1 satdrv=.25 sattype=3 R2 dly=.12 V spread=.5
Bowl and Cable| R1 mat=1 res=10 bright=.4 S5 level=-7 res=6 tune=-12 mat=1 rt:R>S:c:.3:.15:.2 rev=.25
Expressive Friction Lead| F1 mat=1.5 speed=.5 pres=.35 res=1.2 atk=.03 ring=.25 V mode=2 glide=.07 pdst=1 tdst=3 F1 dly=.2 rev=.2 ms:PR>fric.speed:.3
Breath and Bronze| R1 mat=1 res=6 level=-5 bright=.45 F3 level=-17 mat=3 atk=.3 noise=1 rough=.4 speed=.5 rt:F>R:n:.35 rev=.3
Clockwork Harp| S4 res=3 disp=.12 mat=.5 M5 sync=1 div=11 level=-60 dens=.3 tune=0 rt:M>S:i:.4 S4 dly=.2 rev=.2
Heavy Water Organ| R2 mat=1 exc=1 tune=-12 atk=.1 inh=0 res=2 bright=.35 B0 trig=0 tune=-12 level=-9 res=3 rt:R>B:c:.4 V mode=3 uni=3 detune=10 X szmod=.5
Fractured Celeste| R0 mat=2.4 res=4 tune=12 bright=.65 I7 mat=3 level=-12 tune=12 dec=1 ms:VE>reso.geo:.5 ms:R1>pitch:.09 rev=.2 X dly=1 dlydiv=8 R0 dly=.25
Tecton| I0 level=-9 dec=5 tune=-12 mat=.5 R1 mat=1 res=12 bright=.45 S1 trig=0 level=-9 res=6 rt:I>R:i:.4 rt:I>S:c:.6 rt:S>R:c:.3:.2 B0 level=-9 tune=-19 rev=.3 X revtype=2 revdec=4
)BANK"
