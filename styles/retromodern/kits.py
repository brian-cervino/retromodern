"""RetroModern's kits, eight its own (Dec 22): a big live room, a dead 70s room, a toy keyboard, an organ's rhythm box, a neat
little drum machine, clicks, a skipping disc, and things from a desk; then four from
Hyperlands, unchanged (Dec 27: ANALOG 80, RHYTHM 78, ELECTRO 09, NEON 84). Twelve is the most there can be. Each: eight drums (KIT_DEFS: peak, recipe), six
signature hits, six pieces of its own and a clave, a rim and a cowbell (EXTRA_DEFS, PIECES, PERC: name, column name, peak, recipe). tools/kits_ref.py has the
blocks. The order is stored in songs: new kits go before SK-ONE's line, never between these."""
EXTRA_KITS = ["BIG ROOM", "DEAD ROOM", "THRIFT", "RHYTHM BOX", "POSTCARD", "CLICKS", "SKIPPING", "PAPER",
              "ANALOG 80", "RHYTHM 78", "ELECTRO 09", "NEON 84", "SK-ONE"]

# the lanes' column names (tools/gen_kv_tables.py NAME5), and the ones only this style has
NAME5 = {"WL": "LWOOD", "WH": "HWOOD", "KY": "KEYS", "CM": "CRMPL", "SN": "SNAP", "TH": "THUMP", "ST": "STATC", "LP": "LPIP",
         "HP": "HPIP", "WB": "BLOCK", "SK": "SKIP"}
SHORT = {"BIG ROOM": ["K", "S", "CH", "OH", "CY", "LT", "HT", "CP"], "DEAD ROOM": ["K", "S", "CH", "OH", "RD", "LT", "HT", "XS"],
         "THRIFT": ["K", "S", "CH", "OH", "CY", "LT", "HT", "WB"], "RHYTHM BOX": ["K", "S", "CH", "OH", "CY", "LC", "HC", "CL"],
         "POSTCARD": ["K", "S", "CH", "OH", "CY", "LT", "HT", "CP"], "CLICKS": ["TH", "S", "TK", "BH", "ST", "LP", "HP", "PP"],
         "SKIPPING": ["K", "S", "TK", "SK", "CR", "BL", "ZP", "CP"], "PAPER": ["K", "S", "SH", "CM", "KY", "WL", "WH", "SN"]}


def toy(rec, bits=5, rate=9500):
    return ("crush", rec, bits, rate)


KIT_DEFS = {
    # a loud kit in a hall, the microphones too far away and turned up too high: the room is half the sound
    "BIG ROOM": [
        (1.0, ("mix", ("room", ("kick", dict(f=54, f0=165, k=42, dec=8.5, length=.55, click=.7, drive=2.4)), dict(mix=.5, lp=2600)),
               ("noise_hit", dict(bp=240, q=.7, dec=9, length=.45)), .5)),
        (.95, ("mix", ("room", ("drive", ("snare", dict(f1=178, f2=318, tdec=15, ndec=12, nmix=.62, hp=500, length=.4)), 2), dict(mix=.6, lp=6500)),
               ("noise_hit", dict(bp=1100, q=.5, dec=6.5, length=.6)), .55)),
        (.5, ("mix", ("cymbal", dict(fr=[3120, 4230, 5410, 6740, 8150], dec=30, length=.18, hp=3800, noise=.9)),
              ("noise_hit", dict(bp=2600, q=.6, dec=20, length=.24)), .4)),
        (.52, ("mix", ("cymbal", dict(fr=[2870, 3960, 5180, 6490, 7880], dec=4.6, length=.95, hp=3000, noise=.95)),
               ("noise_hit", dict(bp=2400, q=.5, dec=5, length=.9)), .4)),
        (.6, ("mix", ("cymbal", dict(fr=[1980, 2740, 3620, 4710, 5990, 7420], dec=.95, length=2.6, hp=1500, bps=(3200, 5600, 8800), noise=1)),
              ("noise_hit", dict(bp=2200, q=.4, dec=1.6, length=2.2)), .5)),
        (.95, ("room", ("drive", ("tone", dict(f=88, f0=138, k=20, dec=5.5, length=.75, noise=.5, ndec=45)), 1.8), dict(mix=.5, lp=3200))),
        (.92, ("room", ("drive", ("tone", dict(f=139, f0=205, k=22, dec=6.5, length=.62, noise=.5, ndec=45)), 1.8), dict(mix=.5, lp=3600))),
        (.75, ("mix", ("room", ("clap", dict(bursts=4, gap=.013, bp=1250, q=.9, tail=11, length=.45)), dict(mix=.6, lp=5500)),
               ("noise_hit", dict(bp=900, q=.5, dec=8, length=.45)), .35))],
    # a carpeted studio, a towel over every drum, squashed to tape: nothing rings, everything is close
    "DEAD ROOM": [
        (1.0, ("mix", ("kick", dict(f=64, f0=118, k=55, dec=17, length=.3, click=.25, drive=2.2)),
               ("noise_hit", dict(bp=1900, q=1, dec=140, length=.03)), .3)),
        (.9, ("mix", ("drive", ("snare", dict(f1=162, f2=281, tdec=24, ndec=26, nmix=.5, bp=1700, length=.22)), 2.2),
              ("noise_hit", dict(bp=4200, q=.8, dec=38, length=.14)), .35)),
        (.45, ("cymbal", dict(fr=[2950, 3890, 4870, 6030, 7260], dec=50, length=.09, hp=2600, bps=(3800, 5600, 7800), noise=.8))),
        (.46, ("cymbal", dict(fr=[2760, 3710, 4690, 5880, 7050], dec=11, length=.38, hp=2400, bps=(3600, 5400, 7600), noise=.8))),
        (.45, ("mix", ("cymbal", dict(fr=[2210, 3090, 4180, 5490, 6850], dec=4, length=1.1, hp=2200, bps=(3600, 5800, 8200), noise=.18, ping=2450)),
               ("partials", dict(lst=[[2450, .6, 22], [3680, .25, 28]], length=.2)), .5)),
        (.92, ("drive", ("tone", dict(f=94, f0=124, k=30, dec=15, length=.32, noise=.35, ndec=70)), 2)),
        (.9, ("drive", ("tone", dict(f=146, f0=184, k=30, dec=17, length=.28, noise=.35, ndec=70)), 2)),
        (.6, ("partials", dict(lst=[[830, .8, 55], [1640, .5, 70], [395, .4, 45], [2900, .2, 95]], length=.1, noise=.4, nbp=2300, nq=1.2, ndec=120)))],
    # the smallest keyboard in the shop: four square waves, a noise and a bad speaker
    "THRIFT": [
        (.9, toy(("sweep", dict(f0=230, f1=68, k=45, dec=17, length=.2, sq=True)), 5, 10000)),
        (.7, toy(("snare", dict(f1=265, f2=410, tdec=45, ndec=24, nmix=.8, bp=2600, length=.17)), 5, 10000)),
        (.38, toy(("noise_hit", dict(hp=3000, dec=75, length=.05)), 4, 14000)),
        (.4, toy(("noise_hit", dict(hp=2800, dec=17, length=.22)), 4, 14000)),
        (.42, toy(("noise_hit", dict(bp=3400, q=1, dec=5, length=.7)), 5, 9500)),
        (.75, toy(("sweep", dict(f0=235, f1=128, k=14, dec=15, length=.22, sq=True)), 5, 10000)),
        (.75, toy(("sweep", dict(f0=390, f1=228, k=16, dec=18, length=.19, sq=True)), 5, 10000)),
        (.5, toy(("sweep", dict(f0=1080, f1=1020, k=60, dec=48, length=.08, sq=True)), 5, 12000))],
    # the box on top of an organ that plays bossa nova and slow rock: soft sines, filtered hiss, no surprises
    "RHYTHM BOX": [
        (.95, ("tone", dict(f=66, f0=84, k=30, dec=13, length=.38, noise=.06, ndec=220))),
        (.6, ("snare", dict(f1=215, f2=430, tdec=42, ndec=24, nmix=.72, bp=3600, length=.2))),
        (.36, ("noise_hit", dict(bp=8200, q=2.2, dec=58, length=.08))),
        (.38, ("noise_hit", dict(bp=7700, q=2, dec=12, length=.32))),
        (.38, ("noise_hit", dict(bp=6100, q=1.4, dec=4.2, length=.85))),
        (.75, ("tone", dict(f=176, f0=186, k=40, dec=15, length=.32))),
        (.7, ("tone", dict(f=262, f0=276, k=40, dec=18, length=.27))),
        (.5, ("partials", dict(lst=[[2480, 1, 48]], length=.09)))],
    # a tidy machine on a bedroom desk: short, bright, every hit in its place
    "POSTCARD": [
        (1.0, ("mix", ("kick", dict(f=57, f0=210, k=70, dec=13, length=.34, click=.35, drive=1.4)),
               ("click", dict(hp=2600, length=.012, dec=420, noise=.3)), .22)),
        (.85, ("mix", ("snare", dict(f1=208, f2=352, tdec=32, ndec=24, nmix=.66, hp=1700, length=.2)),
               ("click", dict(hp=3200, length=.015, dec=330, noise=.5)), .35)),
        (.42, ("metal", dict(hp=8600, dec=72, length=.07, noise=.35))),
        (.44, ("metal", dict(hp=8000, dec=13, length=.3, noise=.4))),
        (.44, ("metal", dict(fr=[312, 431, 547, 688, 826, 991], hp=6800, dec=3, length=1.3, noise=.5))),
        (.85, ("tone", dict(f=116, f0=188, k=26, dec=11, length=.4, noise=.12, ndec=120))),
        (.82, ("tone", dict(f=174, f0=282, k=28, dec=13, length=.34, noise=.12, ndec=120))),
        (.75, ("clap", dict(bursts=3, gap=.0095, bp=1550, q=1.5, tail=24, length=.22)))],
    # what a needle and a loose cable leave behind; the kick is a thumb on a microphone
    "CLICKS": [
        (.95, ("mix", ("tone", dict(f=50, f0=92, k=45, dec=14, length=.32)), ("click", dict(hp=900, length=.02, dec=260, noise=.2)), .18)),
        (.6, ("mix", ("click", dict(hp=1300, length=.03, dec=170, noise=.7)), ("noise_hit", dict(bp=3100, q=1.1, dec=62, length=.09)), .8)),
        (.4, ("click", dict(hp=7200, length=.008, dec=800, noise=.25))),
        (.34, ("noise_hit", dict(hp=6400, dec=26, length=.16))),
        (.42, ("crackle", dict(length=.7, density=110, lp=9500))),
        (.5, ("sweep", dict(f0=392, f1=392, k=1, dec=38, length=.11))),
        (.45, ("sweep", dict(f0=1174, f1=1174, k=1, dec=48, length=.09))),
        (.6, ("sweep", dict(f0=950, f1=140, k=220, dec=75, length=.05)))],
    # a disc that will not play: the machine cut into slices and glued back in the wrong places
    "SKIPPING": [
        (1.0, ("mix", ("kick", dict(f=52, f0=260, k=85, dec=12, length=.32, click=.4, drive=2)),
               ("stutter", ("click", dict(hp=1500, length=.012, dec=300, noise=.4)), dict(n=3, gate=.009, gap=.021)), .3)),
        (.75, ("stutter", ("snare", dict(f1=235, f2=402, tdec=30, ndec=22, nmix=.7, hp=1500, length=.12)), dict(n=3, gate=.028, gap=.036))),
        (.4, ("crush", ("metal", dict(hp=8000, dec=90, length=.04, noise=.4)), 6, 19000)),
        (.4, ("stutter", ("metal", dict(hp=7400, dec=34, length=.05, noise=.5)), dict(n=3, gate=.016, gap=.027))),
        (.42, ("mix", ("crackle", dict(length=.55, density=320, lp=12000)), ("sweep", dict(f0=2637, f1=2637, k=1, dec=9, length=.4)), .3)),
        (.55, ("stutter", ("sweep", dict(f0=523, f1=523, k=1, dec=12, length=.08)), dict(n=3, gate=.03, gap=.042))),
        (.5, ("crush", ("sweep", dict(f0=3100, f1=390, k=42, dec=21, length=.15)), 5, 12000)),
        (.65, ("crush", ("clap", dict(bursts=4, gap=.018, bp=1900, q=1.2, tail=32, length=.2)), 6, 15000))],
    # a table, a book, a bunch of keys: quiet things recorded close
    "PAPER": [
        (.9, ("mix", ("tone", dict(f=82, f0=112, k=38, dec=19, length=.26, noise=.25, ndec=90)),
              ("partials", dict(lst=[[238, .5, 26], [377, .3, 34]], length=.16)), .4)),
        (.6, ("mix", ("brush", dict(lp=5600, att=.003, dec=34, length=.14, tf=232, tmix=.12)),
              ("noise_hit", dict(bp=2900, q=.8, dec=60, length=.07)), .6)),
        (.36, ("shaker", dict(bp=5200, att=.008, dec=52, length=.08))),
        (.4, ("mix", ("crackle", dict(length=.32, density=900, lp=7500)), ("shaker", dict(bp=3900, att=.05, dec=13, length=.32)), .4)),
        (.42, ("mix", ("partials", dict(lst=[[4120, .8, 12], [5310, .7, 14], [6470, .6, 11], [7890, .45, 16], [9240, .3, 18]], length=.42)),
               ("stutter", ("partials", dict(lst=[[4870, .8, 40], [7010, .6, 45]], length=.05)), dict(n=3, gate=.022, gap=.047)), .8)),
        (.7, ("partials", dict(lst=[[318, 1, 30], [861, .4, 44], [1530, .15, 60]], length=.17, noise=.25, nbp=900, nq=1, ndec=150))),
        (.65, ("partials", dict(lst=[[512, 1, 34], [1385, .4, 50], [2460, .15, 70]], length=.15, noise=.25, nbp=1400, nq=1, ndec=150))),
        (.6, ("mix", ("click", dict(hp=1400, length=.03, dec=230, noise=.5)), ("noise_hit", dict(bp=1950, q=2.2, dec=44, length=.12)), .9))],
    "ANALOG 80": [
        (1, ("kick", dict(f=49, f0=120, k=30, dec=2.6, length=1.0, click=.1))),
        (.8, ("snare", dict(f1=180, f2=330, tdec=16, ndec=14, nmix=.55, hp=1500))),
        (.55, ("metal", dict(dec=55, length=.1))), (.5, ("metal", dict(dec=6, length=.5))),
        (.45, ("metal", dict(hp=5000, dec=2.2, length=1.3, noise=.3))),
        (.85, ("tone", dict(f=95, f0=120, k=25, dec=6, length=.6))), (.8, ("tone", dict(f=150, f0=185, k=25, dec=7, length=.5))),
        (.75, ("clap", dict()))],
    "RHYTHM 78": [
        (.95, ("kick", dict(f=62, f0=80, k=30, dec=9, length=.35, click=0, swell=.004))),
        (.75, ("snare", dict(f1=220, f2=400, tdec=35, ndec=22, nmix=.7, bp=3200))),
        (.5, ("noise_hit", dict(bp=8200, q=6, dec=55, length=.09))), (.45, ("noise_hit", dict(bp=8200, q=6, dec=9, length=.4))),
        (.4, ("noise_hit", dict(hp=6000, dec=3, length=1))),
        (.8, ("tone", dict(f=196, f0=230, k=60, dec=14, length=.3))), (.75, ("tone", dict(f=310, f0=360, k=60, dec=16, length=.25))),
        (.6, ("tone", dict(f=2500, dec=45, length=.1)))],
    "ELECTRO 09": [
        (.9, ("kick", dict(f=54, f0=220, k=34, dec=6.5, length=.5, click=.22, drive=1.3))),
        (.85, ("snare", dict(f1=195, f2=345, tdec=22, ndec=9, nmix=.7, hp=2200))),
        (.55, ("metal", dict(dec=45, length=.1, noise=.6, hp=9000))), (.5, ("metal", dict(dec=5, length=.55, noise=.6, hp=8000))),
        (.45, ("metal", dict(hp=6000, dec=1.6, length=1.6, noise=1))),
        (.85, ("tone", dict(f=105, f0=150, k=14, dec=7, length=.5, noise=.15, ndec=60))),
        (.8, ("tone", dict(f=165, f0=230, k=14, dec=8, length=.45, noise=.15, ndec=60))),
        (.8, ("clap", dict(bursts=4, bp=1250, q=1.6)))],
    "NEON 84": [   # Dec 17 (round 2): a huge gated 80s kit, bright snares in big rooms
        (1, ("mix", ("kick", dict(f=50, f0=165, k=24, dec=3.2, length=.75, click=.4, drive=1.9)),
             ("noise_hit", dict(bp=3500, q=.8, dec=90, length=.02)), .35)),
        (.9, ("mix", ("snare", dict(f1=192, f2=330, tdec=17, ndec=16, nmix=.55, bp=2600, length=.2)),
              ("room", ("snare", dict(f1=190, f2=330, tdec=60, ndec=3, nmix=.95, bp=2100, gate=.27, length=.3)), dict(mix=.65, lp=7000)),
              .8)),
        (.5, ("metal", dict(dec=60, length=.08, noise=.5, hp=9500))), (.45, ("metal", dict(dec=6, length=.5, noise=.5, hp=8200))),
        (.42, ("cymbal", dict(fr=[3100, 4250, 5500, 6900, 8400, 10000], dec=1.3, length=1.8, hp=4500, bps=(6500, 9000, 11500),
                              noise=.85))),
        (.9, ("tone", dict(f=96, f0=235, k=6, dec=3.0, length=.95, noise=.45, ndec=45))),
        (.85, ("tone", dict(f=150, f0=350, k=6, dec=3.4, length=.8, noise=.45, ndec=50))),
        (.8, ("clap", dict(bursts=4, gate=.24, length=.32, bp=1250, q=1.6)))]
}

EXTRA_DEFS = {
    "BIG ROOM": [
        ("TAMBOURINE", "TAMB", .5, ("mix", ("metal", dict(fr=[1190, 1405, 1630, 1870, 2110, 2380], hp=4800, dec=9, length=.42, noise=.4)),
                                    ("noise_hit", dict(bp=3000, q=.6, dec=9, length=.4)), .3)),
        ("FLOOR STOMP", "STMP", .95, ("mix", ("room", ("kick", dict(f=47, f0=96, k=40, dec=9, length=.45, click=.9, drive=2.8)), dict(mix=.6, lp=1800)),
                                      ("noise_hit", dict(bp=420, q=.6, dec=14, length=.35)), .8)),
        ("CROWD CLAP", "CRWD", .7, ("mix", ("room", ("clap", dict(bursts=4, gap=.026, bp=1350, q=.6, tail=8, length=.55)), dict(mix=.7, lp=6000)),
                                    ("clap", dict(bursts=4, gap=.019, bp=2300, q=.9, tail=12, length=.45)), .6)),
        ("TIMPANI", "TIMP", .95, ("mix", ("room", ("partials", dict(lst=[[98, 1, 2.6, 104, 18], [147, .6, 3.4], [196, .35, 4.4], [245, .2, 5.6]],
                                                                   length=1.5, noise=.4, nbp=500, nq=.7, ndec=40)), dict(mix=.4, lp=2200)),
                                  ("noise_hit", dict(bp=180, q=1, dec=7, length=.5)), .3)),
        ("SLEIGH BELLS", "SLGH", .45, ("mix", ("stutter", ("metal", dict(fr=[1490, 1720, 1985, 2240, 2560, 2890], hp=6500, dec=26, length=.09, noise=.1)),
                                                dict(n=3, gate=.05, gap=.062)),
                                       ("metal", dict(fr=[1545, 1790, 2060, 2330, 2650, 2970], hp=7000, dec=10, length=.35, noise=.1)), .5)),
        ("CYMBAL SWELL", "SWEL", .5, ("mix", ("shaker", dict(bp=5200, att=1.0, dec=2.2, length=1.8)),
                                      ("shaker", dict(bp=2300, att=1.1, dec=3, length=1.7)), .45))],
    "DEAD ROOM": [
        ("SHAKER", "SHKR", .42, ("shaker", dict(bp=5600, att=.022, dec=30, length=.13))),
        ("TAMBOURINE", "TAMB", .48, ("metal", dict(fr=[1080, 1290, 1500, 1735, 1950, 2205], hp=4200, dec=19, length=.2, noise=.35))),
        ("DEAD COWBELL", "COWB", .5, ("drive", ("partials", dict(lst=[[548, 1, 24], [822, .8, 26], [1650, .3, 34], [2480, .15, 44]], length=.2,
                                                                noise=.2, nbp=2000, nq=1.5, ndec=120)), 1.5)),
        ("CONGA", "CNGA", .75, ("partials", dict(lst=[[248, 1, 15, 282, 50], [415, .35, 22], [640, .15, 30]], length=.28, noise=.4, nbp=1300, nq=.9, ndec=95))),
        ("CONCERT TOM", "CTOM", .9, ("drive", ("tone", dict(f=205, f0=262, k=26, dec=13, length=.34, noise=.25, ndec=90)), 1.8)),
        ("PHASED CYMBAL", "PHAS", .45, ("scrape", dict(fr=(2140, 3260, 4720, 6550), noise=.9, bp=4300, length=1.1)))],
    "THRIFT": [
        ("COIN", "COIN", .5, toy(("partials", dict(lst=[[988, .5, 60], [1319, 1, 9]], length=.4)), 5, 13000)),
        ("LASER", "LASR", .5, toy(("sweep", dict(f0=3000, f1=180, k=22, dec=12, length=.26, sq=True)), 5, 12000)),
        ("TOY CLAP", "CLAP", .6, toy(("clap", dict(bursts=3, gap=.012, bp=1700, q=1.6, tail=26, length=.2)), 4, 9000)),
        ("DOOR BELL", "DING", .5, toy(("partials", dict(lst=[[1568, 1, 7], [2352, .4, 10], [3136, .25, 13]], length=.5)), 6, 12000)),
        ("TOY VOICE", "VOX", .6, toy(("partials", dict(lst=[[262, 1, 9, 310, 20], [786, .6, 11], [1048, .5, 12], [2620, .2, 16]], length=.28, att=.012,
                                                      noise=.2, nbp=1200, nq=1.5, ndec=14)), 4, 7000)),
        ("LOW BATTERY", "BATT", .55, toy(("sweep", dict(f0=330, f1=70, k=4, dec=3, length=.7, sq=True)), 4, 6500))],
    "RHYTHM BOX": [
        ("CABASA", "CABS", .4, ("shaker", dict(bp=8600, att=.012, dec=34, length=.12))),
        ("GUIRO", "GUIR", .42, ("stutter", ("noise_hit", dict(bp=4300, q=2.5, dec=60, length=.05)), dict(n=3, gate=.022, gap=.032))),
        ("COWBELL", "COWB", .48, ("partials", dict(lst=[[562, 1, 16], [845, .7, 18], [1690, .15, 26]], length=.26))),
        ("LOW BLOCK", "LBLK", .5, ("partials", dict(lst=[[820, 1, 42], [1640, .1, 60]], length=.11))),
        ("HIGH BLOCK", "HBLK", .5, ("partials", dict(lst=[[1230, 1, 46], [2460, .1, 64]], length=.1))),
        ("ORGAN THUMP", "THMP", .85, ("tone", dict(f=98, f0=104, k=30, dec=8, length=.45)))],
    "POSTCARD": [
        ("SHAKER", "SHKR", .4, ("shaker", dict(bp=8800, att=.01, dec=42, length=.09))),
        ("SNAP", "SNAP", .6, ("mix", ("click", dict(hp=1800, length=.025, dec=260, noise=.5)), ("noise_hit", dict(bp=2700, q=2, dec=50, length=.1)), .9)),
        ("COWBELL", "COWB", .5, ("metal", dict(fr=[208, 313], bp=1500, q=1.2, dec=19, length=.22))),
        ("TAMBOURINE", "TAMB", .45, ("metal", dict(fr=[1480, 1710, 1960, 2230, 2510, 2820], hp=7400, dec=22, length=.17, noise=.3))),
        ("SYNTH ZIP", "ZIP", .5, ("sweep", dict(f0=420, f1=2500, k=16, dec=20, length=.17))),
        ("BRIGHT CONGA", "CNGA", .7, ("partials", dict(lst=[[392, 1, 17, 440, 60], [640, .25, 24], [980, .1, 32]], length=.24, noise=.25, nbp=2200, nq=1, ndec=130)))],
    "CLICKS": [
        ("VINYL POP", "VPOP", .5, ("click", dict(hp=260, length=.04, dec=150, noise=.12))),
        ("CLICK ROLL", "ROLL", .42, ("stutter", ("click", dict(hp=4200, length=.012, dec=420, noise=.3)), dict(n=3, gate=.009, gap=.017))),
        ("MODEM", "MODM", .4, ("crush", ("partials", dict(lst=[[1270, .8, 7], [2225, .8, 7], [1650, .4, 9]], length=.3)), 6, 11000)),
        ("CABLE HUM", "HUM", .6, ("partials", dict(lst=[[60, .7, 5], [120, .8, 5], [180, .5, 6], [300, .35, 6], [420, .2, 7]], length=.5, att=.004))),
        ("STATIC RISE", "RISE", .42, ("shaker", dict(bp=7200, att=.35, dec=3.2, length=.62))),
        ("GLASS TICK", "GLAS", .42, ("partials", dict(lst=[[3960, 1, 42], [6240, .6, 55], [8890, .35, 70]], length=.1)))],
    "SKIPPING": [
        ("TAPE STOP", "STOP", .6, ("drive", ("sweep", dict(f0=392, f1=28, k=5, dec=2.6, length=.7, sq=True)), 1.4)),
        ("STUCK NOTE", "STCK", .5, ("stutter", ("partials", dict(lst=[[784, 1, 9], [988, .7, 10], [1175, .5, 11]], length=.12)), dict(n=3, gate=.055, gap=.075))),
        ("REWIND", "RWND", .45, ("crush", ("sweep", dict(f0=350, f1=5200, k=5, dec=5, length=.38)), 6, 16000)),
        ("BIT VOX", "BVOX", .55, ("crush", ("partials", dict(lst=[[330, 1, 10, 392, 26], [990, .6, 12], [1320, .5, 13], [2970, .25, 18]], length=.24,
                                                            att=.008, noise=.3, nbp=1500, nq=1.3, ndec=16)), 5, 8000)),
        ("BUBBLE", "BUBL", .5, ("sweep", dict(f0=300, f1=1500, k=24, dec=17, length=.17))),
        ("SNARE BUZZ", "BUZZ", .6, ("stutter", ("snare", dict(f1=235, f2=402, tdec=60, ndec=60, nmix=.75, hp=2000, length=.04)), dict(n=3, gate=.011, gap=.0145)))],
    "PAPER": [
        ("TYPEWRITER", "TYPE", .5, ("mix", ("click", dict(hp=2100, length=.02, dec=300, noise=.7)),
                                    ("partials", dict(lst=[[1720, .6, 60], [3310, .4, 75], [640, .4, 50]], length=.09)), .7)),
        ("PAPER TEAR", "TEAR", .42, ("mix", ("crackle", dict(length=.5, density=2600, lp=9000)), ("shaker", dict(bp=5000, att=.16, dec=9, length=.45)), .5)),
        ("MUSIC BOX", "MBOX", .5, ("partials", dict(lst=[[2093, 1, 5], [4186, .3, 9], [6530, .35, 14], [11300, .12, 26]], length=.9))),
        ("PENCIL TAP", "PNCL", .5, ("partials", dict(lst=[[2050, .9, 85], [3740, .6, 100], [1120, .4, 70]], length=.06, noise=.3, nbp=3500, nq=1, ndec=200))),
        ("BOOK DROP", "BOOK", .85, ("mix", ("tone", dict(f=104, f0=138, k=30, dec=16, length=.3, noise=.7, ndec=40)),
                                    ("noise_hit", dict(bp=700, q=.7, dec=28, length=.2)), .7)),
        ("GLASS TAP", "GLAS", .45, ("partials", dict(lst=[[1865, 1, 9], [4420, .5, 13], [7650, .25, 20]], length=.5)))],
    "ANALOG 80": [
        ("COWBELL", "COWB", .55, ("drive", ("partials", dict(lst=[[540, 1, 7], [800, .85, 7.5], [1620, .32, 11], [2400, .25, 11],
                                                                  [2700, .1, 14], [4000, .08, 16]], length=.6, noise=.15, nbp=2600,
                                                             nq=1.2, ndec=90)), 1.6)),
        ("HI CONGA", "HCNG", .75, ("partials", dict(lst=[[360, 1, 10, 430, 60], [610, .25, 16], [880, .12, 22]], length=.4, noise=.35,
                                                    nbp=1800, nq=1, ndec=90))),
        ("MARACAS", "MARA", .45, ("shaker", dict(bp=8500, att=.003, dec=40, length=.1))),
        ("LONG BOOM", "BOOM", 1, ("kick", dict(f=40, f0=110, k=16, dec=1, length=2.4, click=.12, drive=2))),
        ("CLAVES", "CLAV", .6, ("partials", dict(lst=[[2450, 1, 28], [6500, .15, 60], [1225, .08, 40]], length=.15, noise=.2, nbp=3000,
                                                 nq=1.5, ndec=300))),
        ("ZAP", "ZAP", .55, ("drive", ("sweep", dict(f0=2600, f1=90, k=30, dec=8, length=.35)), 1.8))],
    "RHYTHM 78": [
        ("GUIRO", "GUIR", .5, ("stutter", ("noise_hit", dict(bp=3000, q=1.6, dec=16, length=.05)), dict(n=3, gate=.022, gap=.032))),
        ("TAMBOURINE", "TAMB", .5, ("mix", ("metal", dict(fr=[1100, 1300, 1520, 1740, 1960, 2210], hp=4500, dec=9, length=.4, noise=.5)),
                                    ("shaker", dict(bp=7500, att=.002, dec=14, length=.35)), .7)),
        ("METAL BEAT", "MBT", .5, ("metal", dict(bp=4200, q=1.4, dec=14, length=.25, noise=.2))),
        ("BONGO", "BONG", .75, ("partials", dict(lst=[[440, 1, 16, 520, 70], [700, .2, 24], [1020, .1, 30]], length=.25, noise=.3,
                                                 nbp=2400, nq=1, ndec=120))),
        ("MARACAS", "MARA", .45, ("shaker", dict(bp=9500, att=.004, dec=35, length=.11))),
        ("COWBELL", "COWB", .55, ("drive", ("partials", dict(lst=[[800, 1, 10], [1100, .85, 10], [2400, .3, 14], [3300, .2, 14],
                                                                  [4000, .08, 18]], length=.4)), 1.5))],
    "ELECTRO 09": [
        ("RIDE", "RIDE", .45, ("metal", dict(fr=[260, 340, 410, 530, 620, 790], dec=2.2, length=1.8, noise=.5, hp=6000))),
        ("LONG CRASH", "LCRS", .45, ("metal", dict(hp=4000, dec=.8, length=3, noise=1))),
        ("RIMSHOT", "RIM", .65, ("drive", ("partials", dict(lst=[[1720, .7, 70], [480, .7, 45], [1080, .35, 60], [2900, .2, 90]],
                                                            length=.1, noise=.45, nbp=3200, nq=1, ndec=110)), 1.8)),
        ("CLAP STACK", "CLPS", .8, ("room", ("clap", dict(bursts=4, gap=.009, bp=1400, q=1.1, tail=7, length=.55)),
                                    dict(mix=.35, lp=7000))),
        ("NOISE RISE", "RISE", .5, ("shaker", dict(bp=4500, att=.45, dec=3, length=.55))),
        ("LONG OPEN HAT", "LOH", .45, ("metal", dict(dec=1.8, length=1.4, noise=.7, hp=7500)))],
    "NEON 84": [
        ("SYN TOM SWEEP", "SWP", .85, ("drive", ("tone", dict(f=80, f0=480, k=7, dec=3, length=1.1, noise=.35, ndec=60)), 1.6)),
        ("ORCH HIT", "ORCH", .85, ("room", ("drive", ("partials", dict(lst=[[262, 1, 4, 300, 60], [330, .8, 5], [392, .8, 5], [523, .6, 6],
                                                                          [659, .4, 7], [784, .35, 8], [131, .5, 4]],
                                                                     length=.9, noise=.6, nbp=2200, nq=.6, ndec=20)), 2.4),
                                    dict(mix=.3, lp=6000))),
        ("GATED TOM", "GTOM", .8, ("snare", dict(f1=100, f2=160, tdec=6, ndec=22, nmix=.4, bp=700, gate=.2, length=.27))),
        ("SNAP", "SNAP", .65, ("mix", ("click", dict(hp=1200, length=.04, dec=200, noise=.6)),
                               ("noise_hit", dict(bp=2300, q=1.6, dec=32, length=.14)), .9)),
        ("CABASA", "CABS", .45, ("shaker", dict(bp=8000, att=.008, dec=28, length=.15))),
        ("REVERSE CYMBAL", "REV", .45, ("shaker", dict(bp=6000, att=1.1, dec=2.5, length=1.2)))],
    "SK-ONE": [   # the toy keyboard, its extras through 8 bits at about 9 kHz
        ("WOOD BLOCK", "WOOD", .5, toy(("partials", dict(lst=[[1150, 1, 40], [2300, .2, 60]], length=.12)), 6, 9000)),
        ("SHAKER", "SHKR", .42, toy(("shaker", dict(bp=3600, att=.012, dec=36, length=.12)), 6, 9000)),
        ("CLAP", "CLAP", .6, toy(("clap", dict(bursts=3, gap=.011, bp=1400, q=1.6, tail=20, length=.25)), 6, 9000)),
        ("COWBELL", "COWB", .5, toy(("partials", dict(lst=[[590, 1, 13], [885, .8, 14], [1770, .25, 20]], length=.32)), 6, 9000)),
        ("LOW THUD", "THUD", .85, toy(("tone", dict(f=78, f0=112, k=30, dec=12, length=.32)), 6, 9000)),
        ("BELL", "DING", .5, toy(("partials", dict(lst=[[1318, 1, 6], [2636, .4, 9], [3950, .15, 13]], length=.7)), 6, 9000))],
}

# each kit's own pedal hat, crash, ride, ride bell, splash and second snare (the drum keyboard's keys 4, 9, 11, 14, 16, 13)
PIECES = {
    "BIG ROOM": [
        ("PEDAL HAT", "PH", .46, ("mix", ("cymbal", dict(fr=[3340, 4410, 5640, 6980], dec=24, length=.2, hp=4200, noise=.7)),
                                  ("noise_hit", dict(bp=620, q=.9, dec=50, length=.09)), .5)),
        ("CRASH", "CRSH", .58, ("mix", ("cymbal", dict(fr=[2390, 3240, 4310, 5530, 6920, 8460], dec=1.1, length=2.4, hp=2100, bps=(4100, 6900, 9900), noise=1)),
                                ("noise_hit", dict(bp=3100, q=.4, dec=2, length=2)), .5)),
        ("RIDE", "RIDE", .46, ("mix", ("cymbal", dict(fr=[2080, 2990, 4150, 5480, 7010], dec=2.1, length=2, hp=2000, bps=(3700, 6300, 9200), noise=.35, ping=2700)),
                               ("noise_hit", dict(bp=3300, q=.5, dec=5, length=.8)), .25)),
        ("RIDE BELL", "BELL", .5, ("mix", ("partials", dict(lst=[[860, 1, 4], [1390, .7, 4.6], [2270, .5, 6], [3350, .3, 8]], length=1.4)),
                                   ("noise_hit", dict(bp=3000, q=.5, dec=7, length=.5)), .15)),
        ("SPLASH", "SPLS", .48, ("mix", ("cymbal", dict(fr=[3510, 4820, 6230, 8010], dec=5, length=.7, hp=3400, noise=.9)),
                                 ("noise_hit", dict(bp=2700, q=.5, dec=8, length=.5)), .4)),
        ("RIM SHOT", "RIMS", .92, ("mix", ("room", ("drive", ("snare", dict(f1=236, f2=421, tdec=13, ndec=17, nmix=.5, hp=900, length=.35)), 2.4), dict(mix=.6, lp=7000)),
                                   ("noise_hit", dict(bp=1500, q=.5, dec=8, length=.5)), .4))],
    "DEAD ROOM": [
        ("PEDAL HAT", "PH", .42, ("mix", ("cymbal", dict(fr=[3120, 4060, 5130, 6380], dec=62, length=.07, hp=3000, bps=(4200, 6000, 8000), noise=.6)),
                                  ("noise_hit", dict(bp=800, q=1, dec=100, length=.04)), .5)),
        ("CRASH", "CRSH", .46, ("cymbal", dict(fr=[1890, 2650, 3540, 4620, 5830, 7180], dec=2.8, length=1.3, hp=1700, bps=(3000, 5000, 7400), noise=.9))),
        ("SIZZLE RIDE", "SIZL", .42, ("mix", ("cymbal", dict(fr=[2010, 2860, 3920, 5180, 6470], dec=2.6, length=1.6, hp=2600, bps=(4400, 6400, 8400), noise=.6, ping=2180)),
                                      ("crackle", dict(length=1.2, density=700, lp=9000)), .2)),
        ("RIDE BELL", "BELL", .48, ("partials", dict(lst=[[985, 1, 9], [1560, .6, 10], [2480, .4, 13], [3700, .2, 18]], length=.6))),
        ("SPLASH", "SPLS", .42, ("cymbal", dict(fr=[3240, 4370, 5690, 7240], dec=9, length=.4, hp=3000, noise=.8))),
        ("TOWEL SNARE", "TWEL", .88, ("drive", ("snare", dict(f1=138, f2=236, tdec=26, ndec=34, nmix=.42, bp=1150, length=.18)), 2.4))],
    "THRIFT": [
        ("PEDAL HAT", "PH", .36, toy(("noise_hit", dict(bp=4600, q=2, dec=95, length=.04)), 4, 11000)),
        ("CRASH", "CRSH", .42, toy(("noise_hit", dict(hp=2000, dec=3.4, length=.9)), 4, 12000)),
        ("RIDE", "RIDE", .4, toy(("metal", dict(fr=[540, 727, 960], bp=4000, q=2, dec=9, length=.4)), 5, 12000)),
        ("RIDE BELL", "BELL", .45, toy(("sweep", dict(f0=1760, f1=1760, k=1, dec=10, length=.35, sq=True)), 5, 13000)),
        ("SPLASH", "SPLS", .4, toy(("noise_hit", dict(bp=5200, q=.8, dec=10, length=.32)), 3, 10000)),
        ("SNARE 2", "SNR2", .65, toy(("noise_hit", dict(bp=1500, q=.8, dec=30, length=.14)), 4, 7000))],
    "RHYTHM BOX": [
        ("PEDAL HAT", "PH", .34, ("noise_hit", dict(bp=6600, q=3, dec=80, length=.06))),
        ("CRASH", "CRSH", .4, ("noise_hit", dict(hp=5200, dec=3, length=1.1))),
        ("RIDE", "RIDE", .38, ("mix", ("noise_hit", dict(bp=7000, q=2.6, dec=7, length=.55)), ("partials", dict(lst=[[3300, .6, 20]], length=.18)), .4)),
        ("RIDE BELL", "BELL", .45, ("partials", dict(lst=[[1660, 1, 14], [2490, .4, 18]], length=.3))),
        ("SPLASH", "SPLS", .38, ("noise_hit", dict(bp=8800, q=1.2, dec=8, length=.42))),
        ("SNARE 2", "SNR2", .58, ("snare", dict(f1=182, f2=364, tdec=34, ndec=16, nmix=.8, bp=2500, length=.26)))],
    "POSTCARD": [
        ("PEDAL HAT", "PH", .4, ("metal", dict(fr=[355, 473, 611, 772], hp=7600, dec=95, length=.05, noise=.2))),
        ("CRASH", "CRSH", .46, ("mix", ("metal", dict(fr=[276, 393, 502, 641, 779, 934], hp=5600, dec=2.3, length=1.6, noise=.8)), ("noise_hit", dict(hp=8200, dec=4, length=1)), .5)),
        ("RIDE", "RIDE", .42, ("metal", dict(fr=[402, 533, 689, 871, 1076], bp=7600, q=1.6, dec=6, length=.7, noise=.08))),
        ("RIDE BELL", "BELL", .46, ("partials", dict(lst=[[1396, 1, 11], [2093, .6, 13], [3322, .3, 18]], length=.45))),
        ("SPLASH", "SPLS", .42, ("metal", dict(hp=9200, dec=9, length=.4, noise=.7))),
        ("SNARE 2", "SNR2", .8, ("snare", dict(f1=246, f2=418, tdec=44, ndec=15, nmix=.78, hp=2600, length=.26)))],
    "CLICKS": [
        ("SOFT TICK", "SOFT", .38, ("click", dict(hp=3600, length=.014, dec=420, noise=.15))),
        ("STATIC CRASH", "CRSH", .4, ("mix", ("crackle", dict(length=1.3, density=420, lp=11000)), ("noise_hit", dict(hp=5400, dec=3, length=1)), .4)),
        ("NEEDLE RIDE", "RIDE", .38, ("mix", ("noise_hit", dict(bp=9200, q=3, dec=11, length=.3)), ("click", dict(hp=6000, length=.01, dec=700, noise=.2)), .7)),
        ("SINE BELL", "BELL", .42, ("sweep", dict(f0=2349, f1=2349, k=1, dec=9, length=.45))),
        ("AIR", "AIR", .34, ("shaker", dict(bp=9500, att=.02, dec=12, length=.32))),
        ("SNARE 2", "SNR2", .55, ("mix", ("noise_hit", dict(bp=1700, q=1.4, dec=48, length=.11)), ("click", dict(hp=2800, length=.012, dec=420, noise=.4)), .7))],
    "SKIPPING": [
        ("CUT HAT", "CUT", .38, ("stutter", ("click", dict(hp=6200, length=.01, dec=650, noise=.5)), dict(n=2, gate=.008, gap=.013))),
        ("CRASH", "CRSH", .42, ("crush", ("metal", dict(hp=5200, dec=2.8, length=1.2, noise=.9)), 5, 13000)),
        ("CUT RIDE", "RIDE", .4, ("stutter", ("metal", dict(fr=[431, 582, 764, 967], bp=6800, q=2, dec=16, length=.09)), dict(n=3, gate=.045, gap=.085))),
        ("PING", "PING", .44, ("crush", ("partials", dict(lst=[[1568, 1, 11], [2349, .5, 13], [3136, .3, 17]], length=.4)), 7, 18000)),
        ("SPLASH", "SPLS", .4, ("crush", ("noise_hit", dict(hp=4500, dec=11, length=.32)), 4, 8500)),
        ("SNARE 2", "SNR2", .7, ("crush", ("snare", dict(f1=228, f2=391, tdec=34, ndec=19, nmix=.7, bp=2300, length=.2)), 5, 11000))],
    "PAPER": [
        ("PAGE TURN", "PAGE", .36, ("shaker", dict(bp=6100, att=.028, dec=40, length=.12))),
        ("COIN SPILL", "SPIL", .42, ("mix", ("metal", dict(fr=[1620, 1890, 2170, 2480, 2790, 3140], hp=6200, dec=4.5, length=.85, noise=.1)),
                                     ("crackle", dict(length=.8, density=160, lp=12000)), .8)),
        ("SPOON", "SPON", .42, ("partials", dict(lst=[[2650, .9, 15], [4380, .7, 18], [6120, .4, 24], [8800, .2, 32]], length=.3))),
        ("SMALL BELL", "BELL", .46, ("partials", dict(lst=[[1480, 1, 5], [2960, .5, 8], [4420, .35, 11], [6300, .15, 17]], length=.95))),
        ("BRUSH SWEEP", "BRSH", .38, ("brush", dict(lp=6000, att=.07, dec=11, length=.36, tf=180, tmix=.03))),
        ("BRUSH TAP", "TAP", .55, ("brush", dict(lp=4600, att=.002, dec=24, length=.18, tf=196, tmix=.22)))],
    "ANALOG 80": [
        ("PEDAL HAT", "PH", .5, ("mix", ("metal", dict(dec=24, length=.22, hp=6500)),
                                 ("noise_hit", dict(bp=1100, q=1.2, dec=90, length=.04)), .5)),
        ("CRASH", "CRSH", .5, ("mix", ("metal", dict(hp=6000, dec=1.3, length=2.2, noise=.5)),
                               ("noise_hit", dict(hp=8000, dec=2.6, length=1.8)), .6)),
        ("RIDE", "RIDE", .45, ("mix", ("metal", dict(fr=[263, 400, 523, 587, 845, 1100], bp=4200, q=1.4, dec=2.4, length=1.7, noise=.08)),
                               ("partials", dict(lst=[[3150, .5, 9], [4720, .25, 12]], length=.4)), .5)),
        ("RIDE BELL", "BELL", .5, ("partials", dict(lst=[[1046, 1, 5], [1570, .75, 6], [2490, .45, 8], [3620, .3, 11], [5210, .15, 14]],
                                                    length=1.2, noise=.12, nbp=5000, nq=1, ndec=60))),
        ("SPLASH", "SPLS", .45, ("metal", dict(hp=7500, dec=7, length=.6, noise=.5))),
        ("SNARE 2", "SNR2", .8, ("snare", dict(f1=205, f2=365, tdec=18, ndec=9, nmix=.8, hp=1900)))],
    "RHYTHM 78": [
        ("PEDAL HAT", "PH", .45, ("noise_hit", dict(bp=7400, q=5, dec=26, length=.18))),
        ("CRASH", "CRSH", .42, ("mix", ("noise_hit", dict(hp=5200, dec=1.7, length=1.7)), ("metal", dict(hp=7000, dec=2.2, length=1.4,
                                                                                                         noise=.2)), .35)),
        ("RIDE", "RIDE", .4, ("mix", ("noise_hit", dict(bp=6200, q=2, dec=3.6, length=1.2)),
                              ("partials", dict(lst=[[2860, .5, 10], [4300, .25, 14]], length=.35)), .45)),
        ("RIDE BELL", "BELL", .5, ("partials", dict(lst=[[1450, 1, 8], [2175, .5, 10], [3480, .3, 13], [4930, .12, 16]], length=.8))),
        ("SPLASH", "SPLS", .4, ("noise_hit", dict(hp=7000, dec=6, length=.55))),
        ("SNARE 2", "SNR2", .7, ("snare", dict(f1=265, f2=480, tdec=40, ndec=26, nmix=.6, bp=4300, length=.25)))],
    "ELECTRO 09": [
        ("PEDAL HAT", "PH", .5, ("mix", ("metal", dict(dec=22, length=.2, noise=.6, hp=8500)),
                                 ("noise_hit", dict(bp=900, q=1, dec=80, length=.04)), .45)),
        ("CRASH", "CRSH", .48, ("mix", ("cymbal", dict(fr=[3720, 4980, 6200, 7450, 8900, 10600], dec=1.0, length=2.4, hp=4200,
                                                       bps=(6500, 9000, 12000), noise=1)), ("noise_hit", dict(hp=6500, dec=1.6,
                                                                                                         length=2.0)), .5)),
        ("RIDE", "RIDE", .45, ("mix", ("cymbal", dict(fr=[2950, 3810, 4620, 5530, 6640, 7980], dec=2.6, length=1.9, hp=3500,
                                                      bps=(5200, 7600, 10400), noise=.18, ping=3400)),
                               ("partials", dict(lst=[[3400, .6, 14], [5100, .3, 18]], length=.3)), .55)),
        ("RIDE BELL", "BELL", .5, ("partials", dict(lst=[[1240, 1, 6], [1860, .6, 7], [2920, .45, 9], [4170, .3, 12], [6050, .15, 16]],
                                                    length=1.1, noise=.1, nbp=6000, nq=1, ndec=70))),
        ("SPLASH", "SPLS", .45, ("cymbal", dict(fr=[4200, 5600, 7100, 8800], dec=5, length=.65, hp=6000, noise=.8))),
        ("SNARE 2", "SNR2", .85, ("snare", dict(f1=232, f2=390, tdec=26, ndec=12, nmix=.8, hp=2600)))],
    "NEON 84": [
        ("PEDAL HAT", "PH", .45, ("metal", dict(dec=26, length=.18, noise=.4, hp=8800))),
        ("CRASH", "CRSH", .48, ("cymbal", dict(fr=[3300, 4400, 5600, 7000, 8500, 10100], dec=1.0, length=2.5, hp=4500,
                                               bps=(6500, 9000, 11500), noise=.9))),
        ("RIDE", "RIDE", .42, ("cymbal", dict(fr=[2600, 3500, 4300, 5200, 6400], dec=1.9, length=1.9, hp=3000,
                                              bps=(4800, 7000, 9600), noise=.4, ping=3300))),
        ("RIDE BELL", "BELL", .5, ("partials", dict(lst=[[1320, 1, 6], [1990, .6, 7], [3110, .4, 9], [4400, .25, 12]], length=1.0,
                                                    noise=.1, nbp=5500, nq=1, ndec=70))),
        ("SPLASH", "SPLS", .42, ("cymbal", dict(fr=[4600, 6100, 7600, 9300], dec=5.5, length=.6, hp=6500, noise=.85))),
        ("SNARE 2", "SNR2", .85, ("room", ("snare", dict(f1=190, f2=320, tdec=14, ndec=22, nmix=.7, bp=2200, gate=.32, length=.4)),
                                  dict(mix=.45, lp=5000)))],
    "SK-ONE": [   # through the toy's 8 bits at about 9 kHz
        ("PEDAL HAT", "PH", .44, toy(("noise_hit", dict(bp=4700, q=2.4, dec=48, length=.09)), 6, 9000)),
        ("CRASH", "CRSH", .44, toy(("noise_hit", dict(hp=2600, dec=2.9, length=1.1)), 6, 9000)),
        ("RIDE", "RIDE", .42, toy(("noise_hit", dict(bp=3700, q=2.8, dec=6, length=.7)), 6, 9000)),
        ("RIDE BELL", "BELL", .48, toy(("partials", dict(lst=[[1108, 1, 8], [1661, .5, 10]], length=.55)), 6, 9000)),
        ("SPLASH", "SPLS", .42, toy(("noise_hit", dict(hp=3300, dec=10, length=.36)), 6, 9000)),
        ("SNARE 2", "SNR2", .68, toy(("snare", dict(f1=222, f2=371, tdec=32, ndec=22, nmix=.65, hp=1300, length=.18)), 6, 9000))],
}
for _k in EXTRA_KITS:
    EXTRA_DEFS[_k] = EXTRA_DEFS[_k] + PIECES[_k]
# (Dec 28, from Hyperlands 1.1.3) every kit's CLAVE, RIM and COWBELL: keys 24, 25, 26 (the notes 75, 76, 67). A kit that has one already gets its partner at
# another pitch. No rooms or stutters (those need the track's echo line). The four kits from Hyperlands and SK-ONE have Hyperlands'
PERC = {
    "BIG ROOM": [   # heard from the back of the hall: the tail is a noise of its own. Its RIM SHOT is a piece
        ("CLAVE", "CLAV", .6, ("mix", ("partials", dict(lst=[[2210, 1, 26], [2236, .4, 22], [4430, .15, 48]], length=.18)),
                               ("noise_hit", dict(bp=2300, q=1.6, dec=11, length=.4)), .22)),
        ("SIDE STICK", "SIDE", .7, ("mix", ("drive", ("partials", dict(lst=[[398, 1, 34], [905, .7, 44], [1720, .5, 62]], length=.14, noise=.6, nbp=2100, nq=.8,
                                                                         ndec=80)), 1.8), ("noise_hit", dict(bp=1500, q=.7, dec=10, length=.42)), .3)),
        ("BIG COWBELL", "COWB", .65, ("mix", ("drive", ("partials", dict(lst=[[472, 1, 7], [708, .85, 7.5], [1420, .4, 11], [2370, .2, 15]], length=.55)), 2),
                                      ("noise_hit", dict(bp=1300, q=.8, dec=8, length=.5)), .16))],
    "DEAD ROOM": [   # its CROSS STICK is one of its 8, its COWBELL (548) a signature hit
        ("CLAVE", "CLAV", .5, ("partials", dict(lst=[[1980, 1, 62], [3950, .12, 90]], length=.08, noise=.25, nbp=2600, nq=1.2, ndec=260))),
        ("TIGHT RIM", "RIM", .7, ("drive", ("partials", dict(lst=[[330, 1, 50], [742, .7, 64], [1490, .45, 85]], length=.09, noise=.5, nbp=1800, nq=.9,
                                                               ndec=120)), 2)),
        ("HIGH COWBELL", "HCOW", .48, ("drive", ("partials", dict(lst=[[731, 1, 28], [1096, .8, 30], [2200, .25, 42]], length=.17, noise=.2, nbp=2300, nq=1.5,
                                                                   ndec=140)), 1.5))],
    "THRIFT": [
        ("CLAVE", "CLAV", .45, toy(("sweep", dict(f0=2350, f1=2350, k=1, dec=48, length=.08, sq=True)), 5, 14000)),
        ("RIM", "RIM", .5, ("mix", toy(("sweep", dict(f0=900, f1=420, k=90, dec=60, length=.06, sq=True)), 4, 11000),
                              toy(("noise_hit", dict(bp=2600, q=1, dec=90, length=.05)), 4, 11000), .6)),
        ("COWBELL", "COWB", .5, ("mix", toy(("sweep", dict(f0=554, f1=554, k=1, dec=15, length=.24, sq=True)), 5, 13000),
                                 toy(("sweep", dict(f0=831, f1=831, k=1, dec=16, length=.24, sq=True)), 5, 13000), .8))],
    "RHYTHM BOX": [   # its CLAVE (2480) is one of its 8, its COWBELL (562) a signature hit
        ("LOW CLAVE", "LCLV", .5, ("partials", dict(lst=[[1865, 1, 44]], length=.1))),
        ("RIM", "RIM", .48, ("partials", dict(lst=[[1420, 1, 88], [610, .4, 72]], length=.07, noise=.18, nbp=3400, nq=1.6, ndec=190))),
        ("HIGH COWBELL", "HCOW", .46, ("partials", dict(lst=[[750, 1, 18], [1127, .7, 20], [2254, .12, 30]], length=.23)))],
    "POSTCARD": [   # its COWBELL is a signature hit
        ("CLAVE", "CLAV", .5, ("partials", dict(lst=[[2637, 1, 38], [5274, .18, 60]], length=.1, noise=.15, nbp=5200, nq=1.2, ndec=330))),
        ("RIM", "RIM", .55, ("mix", ("partials", dict(lst=[[1175, 1, 82], [2093, .5, 98], [523, .45, 68]], length=.075)),
                             ("click", dict(hp=2800, length=.012, dec=380, noise=.4)), .4)),
        ("HIGH COWBELL", "HCOW", .48, ("partials", dict(lst=[[880, 1, 17], [1318, .85, 18], [2637, .3, 26]], length=.24, noise=.15, nbp=3600, nq=1.2, ndec=160)))],
    "CLICKS": [
        ("CLAVE", "CLAV", .42, ("partials", dict(lst=[[3136, 1, 70]], length=.055))),
        ("RIM", "RIM", .48, ("mix", ("click", dict(hp=1900, length=.018, dec=260, noise=.35)), ("sweep", dict(f0=1500, f1=640, k=160, dec=95, length=.045)), .7)),
        ("COWBELL", "COWB", .42, ("partials", dict(lst=[[770, 1, 22], [1209, .9, 24]], length=.16)))],
    "SKIPPING": [
        ("CLAVE", "CLAV", .45, ("crush", ("partials", dict(lst=[[2489, 1, 40], [4978, .3, 60]], length=.09)), 5, 15000)),
        ("RIM", "RIM", .52, ("mix", ("crush", ("sweep", dict(f0=1900, f1=560, k=120, dec=70, length=.06)), 5, 13000),
                             ("crush", ("click", dict(hp=2200, length=.02, dec=260, noise=.6)), 5, 13000), .7)),
        ("COWBELL", "COWB", .5, ("crush", ("partials", dict(lst=[[622, 1, 15, 698, 34], [932, .85, 16], [1865, .3, 24]], length=.24)), 5, 9500))],
    "PAPER": [   # two chopsticks, a ruler on the table's edge, a spoon on a mug
        ("CHOPSTICKS", "STIX", .45, ("partials", dict(lst=[[1650, 1, 58], [2790, .5, 74], [4300, .2, 95]], length=.08, noise=.3, nbp=3000, nq=1, ndec=230))),
        ("RULER", "RULR", .6, ("mix", ("partials", dict(lst=[[196, .8, 24], [610, .6, 42], [1330, .5, 66]], length=.17)),
                               ("click", dict(hp=1600, length=.02, dec=260, noise=.5)), .5)),
        ("TEA MUG", "MUG", .45, ("partials", dict(lst=[[1108, 1, 19], [1174, .6, 21], [2890, .4, 28], [5210, .15, 44]], length=.22, noise=.2, nbp=4200, nq=1.2,
                                                   ndec=280)))],
    "ANALOG 80": [   # the 808's: its clave and cowbell are signature hits, so their low partners
        ("LOW CLAVE", "LCLV", .6, ("partials", dict(lst=[[1840, 1, 24], [4880, .14, 55]], length=.17, noise=.2, nbp=2300, nq=1.5,
                                                    ndec=300))),
        ("RIMSHOT", "RIM", .62, ("drive", ("partials", dict(lst=[[1667, .9, 75], [455, .8, 60], [3330, .15, 95]], length=.09,
                                                            noise=.3, nbp=2800, nq=1, ndec=160)), 2.2)),
        ("LOW COWBELL", "LCOW", .55, ("drive", ("partials", dict(lst=[[405, 1, 6.5], [600, .85, 7], [1215, .32, 10], [1800, .25, 10.5],
                                                                      [2025, .1, 13]], length=.65, noise=.15, nbp=2000, nq=1.2,
                                                                 ndec=90)), 1.6))],
    "RHYTHM 78": [
        ("LOW CLAVE", "LCLV", .55, ("partials", dict(lst=[[1750, 1, 32], [3520, .12, 60]], length=.13))),
        ("RIMSHOT", "RIM", .55, ("partials", dict(lst=[[1900, 1, 85], [760, .55, 70], [3150, .2, 110]], length=.07, noise=.35,
                                                  nbp=3600, nq=1.4, ndec=200))),
        ("LOW COWBELL", "LCOW", .5, ("drive", ("partials", dict(lst=[[560, 1, 11], [770, .85, 11], [1680, .3, 15], [2310, .18, 16]],
                                                                length=.36)), 1.5))],
    "ELECTRO 09": [   # RIMSHOT is a signature hit
        ("CLAVE", "CLAV", .58, ("partials", dict(lst=[[2600, 1, 34], [5230, .2, 60]], length=.12, noise=.25, nbp=5000, nq=1.2,
                                                 ndec=320))),
        ("CROSS STICK", "XSTK", .6, ("partials", dict(lst=[[410, 1, 52], [980, .7, 60], [2150, .4, 80]], length=.11, noise=.5,
                                                      nbp=1900, nq=1, ndec=120))),
        ("COWBELL", "COWB", .55, ("drive", ("partials", dict(lst=[[587, 1, 12], [845, .9, 12], [1761, .35, 17], [2535, .25, 18]],
                                                             length=.34, noise=.2, nbp=3400, nq=1.2, ndec=130)), 1.9))],
    "NEON 84": [   # a LinnDrum / Simmons shine
        ("CLAVE", "CLAV", .58, ("partials", dict(lst=[[2280, 1, 26], [4570, .22, 42], [1140, .1, 40]], length=.16, noise=.25, nbp=4200,
                                                 nq=1.2, ndec=240))),
        ("RIMSHOT", "RIM", .7, ("drive", ("partials", dict(lst=[[345, .9, 26], [1020, .8, 45], [1780, .6, 60], [2890, .3, 80]],
                                                           length=.17, noise=.6, nbp=2700, nq=.8, ndec=70)), 2)),
        ("COWBELL", "COWB", .55, ("drive", ("partials", dict(lst=[[652, 1, 8], [979, .9, 8.5], [1956, .4, 12], [2937, .3, 13],
                                                                  [3912, .15, 16]], length=.5, noise=.3, nbp=3600, nq=1.1, ndec=100)),
                                  1.8))],
    "SK-ONE": [   # the SK-1's 8 bits at ~9 kHz; its CLAVE is one of its 8
        ("LOW CLAVE", "LCLV", .55, ("crush", ("partials", dict(lst=[[1500, 1, 26], [3000, .2, 45]], length=.16)), 7, 9000)),
        ("RIM", "RIM", .55, ("crush", ("partials", dict(lst=[[480, 1, 60], [1650, .7, 80]], length=.1, noise=.5, nbp=2500, nq=1,
                                                        ndec=150)), 6, 9000)),
        ("COWBELL", "COWB", .55, ("crush", ("partials", dict(lst=[[560, 1, 10], [835, .85, 11], [1680, .3, 15]], length=.4)), 6, 9000))]
}
for _k in PERC:
    assert len(PERC[_k]) == 3
    EXTRA_DEFS[_k] = EXTRA_DEFS[_k] + PERC[_k]
CHECK = {}                                                    # (no prototype to match: these were designed here)
