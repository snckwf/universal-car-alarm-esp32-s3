"""Schemi dell'antifurto auto ESP32 con schemdraw, in italiano e in inglese. Uso: python schemi.py
Crea <nome>_it.svg/.png e <nome>_en.svg/.png nella stessa cartella."""
import os
import matplotlib
matplotlib.use("Agg")
import schemdraw, schemdraw.elements as e
Q = os.path.dirname(os.path.abspath(__file__)); LN = "it"
EN = {}
def T(it, en): return it if LN == "it" else en
BLU, ROSSO, VERDE, GRIGIO, ARANCIO = "#1d4ed8", "#b91c1c", "#0f766e", "#64748b", "#b45309"

class Dis:
    def __init__(s, titolo):
        s.d = schemdraw.Drawing(show=False); s.d.config(fontsize=11, font="Segoe UI", lw=1.6, unit=2)
        s.titolo = titolo
    def filo(s, *p, c="black", ls="-"):
        for a, b in zip(p, p[1:]): s.d += e.Line(ls=ls).at(a).to(b).color(c)
    def el(s, k, a, b, lab=None, loc="top", ofst=.15, fs=10, **kw):
        x = k(**kw).at(a).to(b)
        if lab: x = x.label(lab, loc=loc, ofst=ofst, fontsize=fs)
        s.d += x; return x
    def punto(s, *p):
        for a in p: s.d += e.Dot().at(a)
    def gnd(s, *p):
        for a in p: s.d += e.Ground().at(a)
    def txt(s, p, t, c="black", fs=10, al="left", va="center"): s.d += e.Label().at(p).theta(0).label(t, fontsize=fs, color=c, halign=al, valign=va, loc="center", ofst=0)
    def scat(s, x, y, w, h, t, c="black", fs=10.5, riemp="#f1f5f9"):
        s.d += e.Rect(corner1=(0, 0), corner2=(w, h), fill=riemp).at((x, y)).theta(0).color(c)
        s.txt((x + w / 2 - .14, y + h / 2 - .1), t, fs=fs, al="center")
    def term(s, p, t, lato="L", c=BLU):  # capo di un filo con nome del segnale
        s.d += e.Dot(open=True).at(p).color(c); s.txt((p[0] + (-.22 if lato == "L" else .22), p[1]), t, c, 10, "right" if lato == "L" else "left")
    def salva(s, nome, w):
        b = s.d.get_bbox(); s.txt(((b.xmin + b.xmax) / 2, b.ymax + .9), s.titolo, fs=15, al="center")
        s.txt((b.xmin, b.ymin - .7), T("Progetto di Massimiliano Sandrin - eMGi.it - CC BY-SA 4.0", "Design by Massimiliano Sandrin - eMGi.it - CC BY-SA 4.0"), GRIGIO, 9)
        f = os.path.join(Q, f"{nome}_{LN}")
        s.d.save(f + ".svg"); s.d.save(f + ".png", dpi=w, transparent=False); print(os.path.basename(f))

def npn(s, x, y, rb, seg, sopra=True):
    """BC337 con base a sinistra: resistenza di base, 10k base-massa. Restituisce il collettore."""
    q = e.BjtNpn(circle=True).at((x, y)).right().anchor("base"); s.d += q
    s.el(e.Resistor, (x - 2.6, y), (x - .6, y), rb); s.filo((x - .6, y), (x, y)); s.punto((x - .6, y))
    s.el(e.Resistor, (x - .6, y), (x - .6, y - 1.8), "10k", "top", .15); s.gnd((x - .6, y - 1.8))
    s.term((x - 2.6, y), seg)
    c, em = q.absanchors["collector"], q.absanchors["emitter"]; s.filo(tuple(em), (em[0], y - 1.8)); s.gnd((em[0], y - 1.8))
    s.txt((em[0] + .3, y), "BC337", fs=10); return c[0], c[1]

def bobina(s, x, y0, y1, nome):
    """Bobina verticale tra y0 (massa) e y1 (alimentazione) con 1N4007 in parallelo."""
    m = (y0 + y1) / 2
    s.filo((x, y0), (x, m - .5)); s.filo((x, m + .5), (x, y1)); s.scat(x - .35, m - .5, .7, 1, "", riemp="#fff7ed")
    s.txt((x - .5, m), nome, fs=10, al="right")
    a, b = m - 1, m + 1; s.punto((x, a), (x, b)); s.filo((x, a), (x + 1.4, a)); s.filo((x, b), (x + 1.4, b)); s.el(e.Diode, (x + 1.4, a), (x + 1.4, b)); s.txt((x + 1.8, m), "1N4007", fs=10)

def riquadro(s, x, y, w, h, t):
    """Riquadro tratteggiato per le parti optional."""
    s.filo((x, y), (x + w, y), (x + w, y + h), (x, y + h), (x, y), c=ARANCIO, ls="--"); s.txt((x + .3, y + h - .45), t, ARANCIO, 12)

def alimentazione():
    s = Dis(T("Alimentazione e batteria tampone", "Power supply and backup battery"))
    s.term((0, 0), T("+12 V auto\n(sempre attivo)", "Car +12 V\n(always on)"), c=ROSSO)
    s.punto((.8, 0)); s.filo((0, 0), (.8, 0)); s.el(e.Fuse, (.8, 0), (2.8, 0), "F1 3 A"); s.punto((3.4, 0)); s.filo((2.8, 0), (3.4, 0))
    s.el(e.Diode, (3.4, 0), (5.6, 0), "1N5404"); s.punto((6.2, 0)); s.filo((5.6, 0), (7.6, 0))
    # sirena
    s.filo((.8, 0), (.8, 4.4)); s.el(e.Fuse, (.8, 4.4), (2.8, 4.4), "F2 5 A"); s.el(e.Switch, (2.8, 4.4), (5, 4.4), T("modulo relè,\ncanale 1 NA", "relay module,\nchannel 1 NO"))
    s.scat(5, 3.9, 1.8, 1, T("Sirena\n12 V", "12 V\nsiren")); s.filo((6.8, 4.4), (7.4, 4.4), (7.4, 3.6)); s.gnd((7.4, 3.6))
    s.filo((6.2, 0), (6.2, 1.9), (8.2, 1.9)); s.term((8.2, 1.9), T("+12 V protetto: canale 4 (blocco motore), optional telecomando", "Protected +12 V: channel 4 (starter lock), optional remote"), "R", ROSSO)
    # partitore auto
    s.filo((3.4, 0), (3.4, -.6)); s.el(e.Resistor, (3.4, -.6), (3.4, -2.6), "1M", "top"); s.punto((3.4, -3)); s.filo((3.4, -2.6), (3.4, -3)); s.el(e.Resistor, (3.4, -3), (3.4, -5), "220k", "top"); s.gnd((3.4, -5))
    s.filo((3.4, -3), (1.6, -3)); s.punto((1.6, -3)); s.el(e.Capacitor, (1.6, -3), (1.6, -5)); s.txt((1.2, -4), "100 nF", al="right"); s.gnd((1.6, -5)); s.filo((1.6, -3), (.6, -3)); s.term((.6, -3), "GPIO1")
    s.el(e.DiodeTVS, (6.2, 0), (6.2, -2.4)); s.txt((6.6, -1.6), T("TVS 24 V\nauto", "24 V TVS\nautomotive")); s.gnd((6.2, -2.4)); 
    s.scat(7.6, -.9, 2.6, 1.8, "LM2596\n7,2 V" if LN == "it" else "LM2596\n7.2 V"); s.filo((8.9, -.9), (8.9, -2.4)); s.gnd((8.9, -2.4))
    s.el(e.Schottky, (10.2, 0), (12.4, 0), "1N5822"); s.punto((13.6, 0)); s.filo((12.4, 0), (17, 0)); s.txt((13.6, .45), T("NODO 6,9 V", "6.9 V NODE"), VERDE, al="center")
    # tampone
    s.punto((15.6, 0)); s.filo((13.6, 0), (13.6, -.6)); s.el(e.ResistorIEC, (13.6, -.6), (13.6, -3)); s.txt((13.15, -1.8), T("2 x 10 ohm 1/2 W\nin parallelo\n(ricarica)", "2 x 10 ohm 1/2 W\nin parallel\n(charge)"), al="right")
    s.el(e.Schottky, (15.6, -3), (15.6, -.6)); s.filo((15.6, -.6), (15.6, 0)); s.txt((16.1, -1.8), T("1N5822\n(scarica)", "1N5822\n(discharge)"))
    s.filo((13.6, -3), (13.6, -3.6), (15.6, -3.6), (15.6, -3)); s.punto((14.6, -3.6)); s.el(e.Fuse, (14.6, -3.6), (14.6, -5.4), "F3 2 A", "top"); s.punto((14.6, -5.8)); s.filo((14.6, -5.4), (14.6, -5.8))
    s.el(e.Battery, (14.6, -7.6), (14.6, -5.8)); s.txt((14, -6.9), T("Tampone piombo\n6 V 4-4,5 Ah", "Lead-acid backup\n6 V 4-4.5 Ah"), al="right"); s.gnd((14.6, -7.6))
    s.filo((14.6, -5.8), (16, -5.8)); s.el(e.Resistor, (16, -5.8), (18, -5.8), "1M"); s.punto((18.6, -5.8)); s.filo((18, -5.8), (21.6, -5.8)); s.el(e.Resistor, (18.6, -5.8), (18.6, -7.6), "220k", "top"); s.gnd((18.6, -7.6)); s.punto((20.3, -5.8)); s.el(e.Capacitor, (20.3, -5.8), (20.3, -7.6), "100 nF", "top", .25); s.gnd((20.3, -7.6)); s.term((21.6, -5.8), "GPIO2", "R")
    s.scat(17, -.9, 2.6, 1.8, T("XL6009\nalza/abbassa\n5,1 V", "XL6009\nstep-up/down\n5.1 V")); s.filo((18.3, -.9), (18.3, -2.4)); s.gnd((18.3, -2.4))
    s.filo((19.6, 0), (24, 0)); s.punto((21, 0)); s.filo((21, 0), (21, 3.3), (24, 3.3)); s.punto((21, 1.9)); s.filo((21, 1.9), (24, 1.9)); s.scat(24, 2.8, 3.4, 1, T("ESP32-S3 pin 5V", "ESP32-S3 5V pin")); s.scat(24, 1.4, 3.4, 1, T("VCC modulo 4 relè", "4-relay module VCC")); s.punto((20.4, 0)); s.el(e.Capacitor2, (20.4, 0), (20.4, -2.2)); s.txt((20.9, -1.5), "1000 uF"); s.gnd((20.4, -2.2))
    s.el(e.Switch, (21.4, 0), (23.6, 0), T("canale 3 NC", "channel 3 NC"), nc=True); s.punto((23.6, 0)); s.filo((23.6, 0), (24.6, 0)); s.scat(24.6, -.5, 2.2, 1, T("Modem 5V", "Modem 5V"))
    s.el(e.Capacitor2, (23.6, 0), (23.6, -2.2)); s.txt((24.1, -1.3), "1000 uF"); s.gnd((23.6, -2.2))
    s.txt((0, -7), T("Taratura LM2596: tampone scollegata, 7,2 V in uscita;\na tampone carica ritoccare per 6,85 V ai suoi morsetti.\nTaratura XL6009: 5,1 V prima di collegare ESP32 e modem.\nMai USB e pin 5V insieme.", "Trim LM2596: backup battery disconnected, 7.2 V output;\nwith the battery charged, adjust for 6.85 V at its terminals.\nTrim XL6009: 5.1 V before connecting ESP32 and modem.\nNever use USB and the 5V pin together."), GRIGIO)
    s.salva("1_alimentazione_tampone", 110)

def centralina():
    s = Dis(T("Centralina ESP32-S3: tutti i collegamenti", "ESP32-S3 control unit: all connections"))
    sx = [("GPIO4", T("ZONA 1 ant. sinistra", "ZONE 1 front left")), ("GPIO5", T("ZONA 2 ant. destra", "ZONE 2 front right")), ("GPIO6", T("ZONA 3 post. sinistra", "ZONE 3 rear left")), ("GPIO7", T("ZONA 4 post. destra", "ZONE 4 rear right")), ("GPIO15", T("ZONA 5 portellone", "ZONE 5 tailgate")), ("GPIO16", T("ZONA 6 cofano", "ZONE 6 bonnet")), ("GPIO17", T("TELECOMANDO (optional)", "REMOTE (optional)")), ("GPIO11", T("PULSANTE NASCOSTO", "HIDDEN BUTTON")), ("GPIO12", T("QUADRO +15", "IGNITION +15")), ("GPIO1", T("TENSIONE AUTO", "CAR VOLTAGE")), ("GPIO2", T("TENSIONE TAMPONE", "BACKUP VOLTAGE"))]
    dx = [("5V", T("+5,1 V da XL6009", "+5.1 V from XL6009")), ("GND", T("massa comune", "common ground")), ("GPIO13", T("IN1 sirena", "IN1 siren")), ("GPIO21", T("IN2 frecce", "IN2 hazard lights")), ("GPIO47", T("IN4 blocco motore", "IN4 starter lock")), ("GPIO40", T("IN3 modem", "IN3 modem")), ("GPIO14", T("LED TETTO", "ROOF LED")), ("GPIO8", T("SDA  MPU6050", "SDA  MPU6050")), ("GPIO9", T("SCL  MPU6050", "SCL  MPU6050")), ("GPIO41", T("TX  verso RX del modem", "TX  to modem RX")), ("GPIO42", T("RX  dal TX del modem", "RX  from modem TX"))]
    X, Y, W, P = 6.5, 0, 5, .8; H = P * 12
    s.scat(X, Y, W, H, "ESP32-S3\nDevKitC-1\nN16R8", fs=13)
    for i, (a, b) in enumerate(sx):
        y = Y + H - P * (i + 1); s.filo((X - 1.2, y), (X, y)); s.txt((X + .15, y), a); s.term((X - 1.2, y), b)
    for i, (a, b) in enumerate(dx):
        y = Y + H - P * (i + 1); s.filo((X + W, y), (X + W + 1.2, y)); s.txt((X + W - .15, y), a, al="right"); s.term((X + W + 1.2, y), b, "R", ROSSO if a == "5V" else BLU)
    s.txt((20.2, 8.9), T("Moduli", "Modules"), VERDE, 12)
    s.scat(20.2, 6.6, 6.4, 1.8, T("MPU6050 GY-521\nVCC a 3V3, GND, SDA, SCL\nAD0 a massa (indirizzo 0x68)", "MPU6050 GY-521\nVCC to 3V3, GND, SDA, SCL\nAD0 to ground (address 0x68)"))
    s.scat(20.2, 4.2, 6.4, 1.9, T("Modem A7670E con GNSS\n5V dal canale 3 NC, GND\nRX, TX a logica 3,3 V", "A7670E modem with GNSS\n5V from channel 3 NC, GND\nRX, TX at 3.3 V logic"))
    s.scat(20.2, 1.5, 6.4, 2.2, T("Modulo 4 relè 5 V, optoisolato\ntrigger basso, VCC a 5,1 V, GND\nponticello VCC/JD-VCC inserito\nIN1-IN4 dai BC337", "4-relay 5 V module, optocoupled\nlow-level trigger, VCC to 5.1 V, GND\nVCC/JD-VCC jumper fitted\nIN1-IN4 from the BC337s"))
    s.txt((20.2, .7), T("Liberi: 10, 18, 38, 39, 48 (17 senza telecomando)", "Free: 10, 18, 38, 39, 48 (17 without the remote)"), GRIGIO); s.txt((20.2, .15), T("Non usare: 0, 3, 19, 20, 35-37, 43-46", "Do not use: 0, 3, 19, 20, 35-37, 43-46"), GRIGIO)
    # dettagli
    y = -4.6; s.txt((-1, -1.6), T("Ingresso di zona (uguale per 6)", "Zone input (same for all 6)"), VERDE, 12)
    s.el(e.Switch, (0, y - 1.8), (0, y), None); s.gnd((0, y - 1.8)); s.txt((.55, y - 1.15), T("pulsante\noriginale", "original\nswitch")); s.el(e.Diode, (2.2, y), (0, y), "1N4148", "bottom"); s.punto((2.8, y)); s.filo((2.2, y), (3.8, y)); s.punto((3.8, y))
    s.el(e.Resistor, (2.8, y), (2.8, y + 1.8), "47k", "top"); s.term((2.8, y + 1.8), "3V3", "R", ROSSO); s.el(e.Capacitor, (3.8, y), (3.8, y - 1.8), "100 nF", "top", .25); s.gnd((3.8, y - 1.8)); s.el(e.Resistor, (3.8, y), (5.8, y), "1k"); s.term((5.8, y), T("ZONA n", "ZONE n"), "R")
    s.txt((9.2, -1.6), T("Lettura del quadro", "Ignition sensing"), VERDE, 12); cx, cy = npn(s, 12.6, y, "47k", ""); s.txt((9.9, y - .55), T("+15 quadro\ntramite F4 1 A", "+15 ignition\nvia F4 1 A"), ROSSO, al="center", va="top")
    s.filo((cx, cy), (cx, y + .9)); s.punto((cx, y + .9)); s.el(e.Resistor, (cx, y + .9), (cx, y + 2.5), "47k", "top"); s.term((cx, y + 2.5), "3V3", "R", ROSSO); s.filo((cx, y + .9), (cx + 1.6, y + .9)); s.punto((cx + 1.6, y + .9)); s.el(e.Capacitor, (cx + 1.6, y + .9), (cx + 1.6, y - 1.8)); s.txt((cx + 2, y - .45), "100 nF"); s.gnd((cx + 1.6, y - 1.8)); s.filo((cx + 1.6, y + .9), (cx + 2.4, y + .9)); s.term((cx + 2.4, y + .9), "GPIO12", "R")
    s.txt((20.2, -1.6), T("Pulsante nascosto, LED", "Hidden button, LED"), VERDE, 12)
    s.el(e.Switch, (20.6, y + 1.7), (22.8, y + 1.7)); s.filo((20.6, y + 1.7), (20.6, y + 1.2)); s.gnd((20.6, y + 1.2)); s.el(e.Resistor, (22.8, y + 1.7), (24.8, y + 1.7), "1k"); s.term((24.8, y + 1.7), "GPIO11", "R"); s.txt((20.4, y + 2.35), T("pull-up interno", "internal pull-up"), GRIGIO, 9)
    s.el(e.LED, (22.8, y - 1), (20.6, y - 1), T("LED rosso", "red LED"), "bottom"); s.filo((20.6, y - 1), (20.6, y - 1.6)); s.gnd((20.6, y - 1.6)); s.el(e.Resistor, (22.8, y - 1), (24.8, y - 1), "150"); s.term((24.8, y - 1), "GPIO14", "R")
    y = -12; s.txt((-1, -8.4), T("Pilotaggio del modulo relè (uguale per 4)", "Relay module driver (same for all 4)"), VERDE, 12); cx, cy = npn(s, 3.2, y, "1k", "GPIO"); s.filo((cx, cy), (cx, y + 1.6), (cx + 1.4, y + 1.6)); s.term((cx + 1.4, y + 1.6), "IN1-IN4", "R")
    s.txt((9.2, -8.4), T("Canali del modulo", "Module channels"), VERDE, 12)
    r = [(T("Canale", "Channel"), "GPIO", T("Contatto", "Contact"), T("Comune (COM)", "Common (COM)"), T("Va a", "Goes to")), (T("1 sirena", "1 siren"), "13", T("NA", "NO"), T("+12 V dopo F2 (A3)", "+12 V after F2 (A3)"), T("sirena + (A4)", "siren + (A4)")), (T("2 frecce", "2 hazard lights"), "21", T("NA", "NO"), "B2", "B3"), ("3 modem", "40", "NC", "5,1 V" if LN == "it" else "5.1 V", T("5V del modem", "modem 5V")), (T("4 blocco motore", "4 starter lock"), "47", T("NA", "NO"), T("+12 V protetto", "protected +12 V"), T("B4, bobina del relè 30/40 A", "B4, 30/40 A relay coil"))]
    for i, q in enumerate(r):
        for x, t in zip((9.2, 13, 14.8, 17, 21.6), q): s.txt((x, -9.4 - i * .75), t, "black" if i else GRIGIO)
    s.filo((9.2, -9.8), (27, -9.8), c=GRIGIO)
    s.txt((9.2, -13.6), T("Le resistenze da 10k tengono i relè a riposo mentre l'ESP32 si avvia o è spento.\nCon l'ESP32 a 3,3 V diretto sugli ingressi un modulo a 5 V può restare in uno stato incerto: per questo ci sono i BC337.\nEsistono anche moduli a trigger alto o selezionabile: qui serve quello a trigger basso.", "The 10k resistors keep the relays off while the ESP32 boots or is unpowered.\nDriven directly at 3.3 V, the inputs of a 5 V module may be left in an uncertain state: hence the BC337s.\nHigh-level or selectable trigger modules also exist: this one must be low-level trigger."), GRIGIO)
    # optional
    riquadro(s, -1, -20.6, 28.2, 5.2, T("Optional: telecomando", "Optional: remote control")); y = -17.6
    s.term((2.6, y), T("+12 V protetto", "protected +12 V"), c=ROSSO); s.filo((2.6, y), (3, y)); s.el(e.Fuse, (3, y), (5, y), "F5 0,5 A" if LN == "it" else "F5 0.5 A"); s.filo((5, y), (11.6, y)); s.filo((4.6, y - .7), (11.6, y - .7)); s.gnd((4.6, y - .7)); s.filo((8.4, y - 1.4), (11.6, y - 1.4)); s.gnd((8.4, y - 1.4)); s.filo((7, y - 2.1), (11.6, y - 2.1)); s.el(e.Resistor, (5, y - 2.1), (7, y - 2.1), "1k", "bottom"); s.term((5, y - 2.1), "GPIO17")
    s.scat(11.6, y - 2.6, 2.6, 3.2, T("connettore\nestraibile\n4 poli", "4-pin\nplug-in\nconnector"), riemp="#fff7ed")
    for k, t in enumerate(("+12 V", "GND", T("COM canale 1", "channel 1 COM"), T("NA canale 1", "channel 1 NO"))): s.filo((14.2, y - .7 * k), (15.4, y - .7 * k)); s.txt((15.6, y - .7 * k), t, fs=9.5)
    s.scat(18.4, y - 2.6, 4, 3.2, T("Ricevitore\n433,92 MHz\ncanale 1 a impulso", "433.92 MHz\nreceiver\nchannel 1, pulse mode"), riemp="#fff7ed"); s.txt((22.8, y - 1), T("Di serie è spento:\nsi attiva nella pagina\nImpostazioni.", "Off by default:\nenable it in the\nsettings page."), GRIGIO)
    s.salva("2_centralina_esp32", 110)

def comune(s, chiave):
    """Parte in comune: comando del rele' di blocco, lettura quadro, frecce, portiera."""
    s.txt((0, -2.6), T("Comando del relè di blocco", "Starter lock relay drive"), VERDE, 12)
    s.term((.6, -4.6), T("+12 V\nprotetto", "protected\n+12 V"), c=ROSSO); s.filo((.6, -4.6), (1.2, -4.6)); s.el(e.Switch, (1.2, -4.6), (3.6, -4.6), T("modulo relè, canale 4 NA\n(GPIO47)", "relay module, channel 4 NO\n(GPIO47)")); s.filo((3.6, -4.6), (6, -4.6)); s.d += e.Dot(open=True).at((4.8, -4.6)).color(BLU); s.txt((4.8, -5), "B4", BLU, 10, "center")
    bobina(s, 6, -8.4, -4.6, T("bobina\n85-86", "coil\n85-86")); s.gnd((6, -8.4)); s.txt((5.8, -8.1), "B5", BLU, 10, "right")
    s.txt((10.8, -2.6), T("Quattro frecce", "Hazard lights"), VERDE, 12); a, b = 11.4, 16.6
    s.filo((a, -4.6), (12.9, -4.6)); s.el(e.Switch if chiave else e.Button, (12.9, -4.6), (15.1, -4.6), T("pulsante originale\n" + ("a scatto" if chiave else "a ritorno"), "original button\n" + ("latching" if chiave else "momentary"))); s.filo((15.1, -4.6), (b, -4.6))
    s.punto((a, -4.6), (b, -4.6)); s.filo((a, -4.6), (a, -6.6), (12.9, -6.6)); s.el(e.Switch, (12.9, -6.6), (15.1, -6.6), T("modulo relè, canale 2 NA\n(GPIO21)", "relay module, channel 2 NO\n(GPIO21)"), "bottom", .3); s.filo((15.1, -6.6), (b, -6.6), (b, -4.6))
    s.filo((a, -4.6), (a, -3.9)); s.d += e.Dot(open=True).at((a, -3.9)); s.txt((a - .2, -3.6), T("comune", "common"), al="left", fs=9); s.filo((b, -4.6), (17.4, -4.6)); s.scat(17.4, -5.1, 2.9, 1, T("Intermittenza", "Flasher unit") if chiave else T("Centralina\ndell'auto", "Car body\ncomputer"))
    s.txt((10.8, -8.7), T("Impostazione: frecce in modo \"mantenuto\"", "Setting: hazard lights in \"latching\" mode") if chiave else T("Impostazione: frecce in modo \"impulso\"", "Setting: hazard lights in \"momentary\" mode"), BLU)
    s.txt((22, -2.6), T("Portiera", "Door"), VERDE, 12)
    s.el(e.Switch, (22.6, -6.6), (22.6, -4.6)); s.gnd((22.6, -6.6)); s.txt((23.2, -5.8), T("pulsante porta\nverso massa", "door switch\nto ground") if chiave else T("microinterruttore\nnella serratura", "microswitch\nin the lock")); s.el(e.Diode, (25.4, -4.6), (22.6, -4.6), "1N4148"); s.term((25.4, -4.6), T("ZONA 1-4", "ZONES 1-4"), "R")
    s.txt((22, -8.4), T("Il filo originale resta collegato:\nci si deriva in parallelo.", "The original wire stays connected:\ntap it in parallel."), GRIGIO)

def variante_a():
    s = Dis(T("Avviamento a chiave", "Key start"))
    s.term((0, 1), T("+12 V auto (30)", "Car +12 V (30)"), c=ROSSO); s.filo((0, 1), (1, 1)); s.scat(1, -.6, 3.2, 3.2, T("Blocchetto\nchiave", "Ignition\nswitch"))
    s.txt((4.05, 1.9), "15", al="right"); s.txt((4.05, 0), "50", al="right")
    s.filo((4.2, 1.9), (6.4, 1.9)); s.punto((5.2, 1.9)); s.scat(6.4, 1.4, 3.2, 1, T("Servizi dell'auto", "Car systems")); s.filo((5.2, 1.9), (5.2, 3.4), (6.4, 3.4)); s.el(e.Fuse, (6.4, 3.4), (8.4, 3.4), "F4 1 A"); s.filo((8.4, 3.4), (10.6, 3.4)); s.term((10.6, 3.4), T("QUADRO +15 (47k, BC337, GPIO12)", "IGNITION +15 (47k, BC337, GPIO12)"), "R")
    s.filo((4.2, 0), (8, 0)); s.txt((6, .25), T("filo 50, tagliato", "wire 50, cut"), ROSSO, 9, "center", "bottom"); s.txt((7.9, -.35), "30", fs=9, al="right"); s.el(e.Switch, (8, 0), (11, 0), T("contatto NC\nrelè 30/40 A", "NC contact\n30/40 A relay"), nc=True); s.txt((11.1, -.35), "87a", fs=9)
    s.filo((11, 0), (15, 0)); s.scat(15, -.5, 3.6, 1, T("Motorino\nd'avviamento (50)", "Starter motor\n(terminal 50)"))
    s.txt((20, 1.5), T("Centralina spenta o guasta: contatto chiuso, l'auto parte.\nIl blocco apre solo il comando dell'avviamento.\nMai su pompa carburante, accensione o cavo grosso\ndella batteria. Sezione dei fili come l'originale.", "Control unit off or faulty: contact closed, the car starts.\nThe lock only opens the starter command.\nNever on fuel pump, ignition coil or the thick battery\ncable. Use the same wire gauge as the original."), GRIGIO)
    comune(s, True); s.salva("3_variante_a_chiave", 110)

def variante_b():
    s = Dis(T("Pulsante start / keyless", "Start button / keyless"))
    s.scat(0, .9, 2.6, 1, T("Pulsante start", "Start button")); s.filo((2.6, 1.4), (4, 1.4)); s.scat(4, -.4, 3, 3, T("Centralina\ndell'auto", "Car body\ncomputer")); s.txt((3.6, -1), T("non toccare", "do not touch"), ROSSO, 9, "center")
    s.filo((7, 0), (9, 0)); s.txt((8, .25), T("filo tagliato", "cut wire"), ROSSO, 9, "center", "bottom"); s.txt((8.9, -.35), "30", fs=9, al="right"); s.el(e.Switch, (9, 0), (12, 0), T("contatto NC\nrelè 30/40 A", "NC contact\n30/40 A relay"), nc=True); s.txt((12.1, -.35), "87a", fs=9)
    s.filo((12, 0), (13.6, 0)); s.scat(13.6, -.5, 2.6, 1, T("bobina relè\navviamento", "starter relay\ncoil"), riemp="#fff7ed"); s.filo((16.2, 0), (16.8, 0), (16.8, -.5)); s.gnd((16.8, -.5))
    s.term((12.4, 1.9), T("+12 V auto", "Car +12 V"), c=ROSSO); s.filo((12.4, 1.9), (13.8, 1.9)); s.el(e.Switch, (13.8, 1.9), (16, 1.9), T("contatto relè avviamento", "starter relay contact")); s.filo((14.9, .5), (14.9, 1.75), c=GRIGIO, ls="--"); s.filo((16, 1.9), (17.4, 1.9)); s.scat(17.4, 1.4, 3, 1, T("Motorino\nd'avviamento", "Starter\nmotor"))
    s.term((0, 4), T("+15 da un fusibile\nsotto quadro", "+15 from a fuse\nunder ignition"), c=ROSSO); s.filo((0, 4), (1, 4)); s.el(e.Fuse, (1, 4), (3, 4), "F4 1 A"); s.filo((3, 4), (4.4, 4)); s.term((4.4, 4), T("QUADRO +15 (47k, BC337, GPIO12)", "IGNITION +15 (47k, BC337, GPIO12)"), "R")
    s.txt((21.6, 1.5), T("Il contatto NC sta in serie alla bobina: poca corrente.\nCentralina spenta o guasta: contatto chiuso, l'auto parte.\nNon toccare pulsante start, bloccasterzo e CAN bus.\nCon lo start-stop il blocco non scatta mai in marcia:\nserve prima l'antifurto inserito a quadro spento.", "The NC contact is in series with the coil: low current.\nControl unit off or faulty: contact closed, the car starts.\nDo not touch start button, steering lock and CAN bus.\nWith start-stop the lock never trips while driving:\nthe alarm must first be armed with the ignition off."), GRIGIO)
    comune(s, False); s.salva("4_variante_b_start", 110)

def blocchi():
    s = Dis(T("Schema a blocchi", "Block diagram")); R = "#fee2e2"; V = "#dcfce7"; B = "#dbeafe"; G = "#fef3c7"
    def bl(x, y, t, c, w=5.2, h=1.5): s.scat(x, y, w, h, t, riemp=c)
    def fr(a, b, t="", c="black", dop=False):
        s.d += e.Arrow(double=dop).at(a).to(b).color(c)
        if t: s.txt(((a[0] + b[0]) / 2, a[1] + .28), t, GRIGIO, 9, "center")
    bl(0, 8.4, T("6 zone: portiere,\nportellone, cofano", "6 zones: doors,\ntailgate, bonnet"), B); bl(0, 6.2, T("Quadro +15", "Ignition +15"), B); bl(0, 4, T("Pulsante nascosto", "Hidden button"), B); bl(0, 1.8, T("MPU6050: inclinazione\ne vibrazione", "MPU6050: tilt\nand vibration"), B); riquadro(s, -.4, -2.5, 6, 3, "Optional"); s.scat(0, -2.1, 5.2, 1.7, T("Ricevitore 433 MHz\n+ telecomando", "433 MHz receiver\n+ remote control"), riemp="#fff7ed"); s.filo((5.2, -1.2), (7.4, -1.2), (7.4, .1), c=ARANCIO, ls="--"); s.d += e.Arrow().at((7.4, .1)).to((9, .1)).color(ARANCIO)
    s.scat(9, -.4, 5.6, 10.3, T("ESP32-S3\n\nmacchina a stati\nregistro eventi\nimpostazioni salvate\npagina web\nwatchdog", "ESP32-S3\n\nstate machine\nevent log\nsaved settings\nweb page\nwatchdog"), fs=12, riemp="#e2e8f0")
    for y in (9.15, 6.95, 4.75, 2.55): fr((5.2, y), (9, y))
    bl(18.4, 8.4, T("Relè 1 -> sirena 12 V", "Relay 1 -> 12 V siren"), V); bl(18.4, 6.2, T("Relè 2 -> pulsante\nquattro frecce", "Relay 2 -> hazard\nlights button"), V); bl(18.4, 4, T("Relè 4 -> relè 30/40 A NC\n-> comando avviamento", "Relay 4 -> 30/40 A NC relay\n-> starter command"), V); bl(18.4, 1.8, T("LED sul tetto", "Roof LED"), V); bl(18.4, -.4, T("Modem A7670E\n4G/2G + GNSS", "A7670E modem\n4G/2G + GNSS"), G)
    for y in (9.15, 6.95, 4.75, 2.55): fr((14.6, y), (18.4, y))
    fr((14.6, .35), (18.4, .35), "UART", dop=True); bl(27, .7, T("Telefono: SMS", "Phone: SMS"), "#fff", 4.2, 1.1); bl(27, -1.5, T("Satelliti GPS", "GPS satellites"), "#fff", 4.2, 1.1); s.d += e.Arrow(double=True).at((23.6, .7)).to((27, 1.2)).color(ARANCIO); s.d += e.Arrow().at((27, -.9)).to((23.6, 0)).color(ARANCIO)
    bl(9.4, 11.8, T("Telefono: pagina web", "Phone: web page"), "#fff", 4.8, 1.1); fr((11.8, 11.8), (11.8, 9.9), dop=True, c=ARANCIO); s.txt((12.1, 10.85), "Wi-Fi", GRIGIO, 9)
    y = -5; bl(0, y, T("Batteria auto 12 V", "12 V car battery"), R, 4.2); bl(6.4, y, T("F1 3 A, 1N5404, TVS\nLM2596 7,2 V", "F1 3 A, 1N5404, TVS\nLM2596 7.2 V"), R, 5); bl(13.6, y, T("Nodo 6,9 V", "6.9 V node"), R, 3.4); bl(19.2, y, T("XL6009 5,1 V\n(alza/abbassa)", "XL6009 5.1 V\n(step-up/down)"), R, 4.2); bl(13.1, y - 2.8, T("Tampone 6 V 4 Ah", "6 V 4 Ah backup"), R, 4.4)
    fr((4.2, y + .75), (6.4, y + .75)); fr((11.4, y + .75), (13.6, y + .75)); fr((17, y + .75), (19.2, y + .75)); s.d += e.Arrow(double=True).at((15.3, y)).to((15.3, y - 1.3)); s.txt((15.6, y - .65), T("ricarica / scarica", "charge / discharge"), GRIGIO, 9)
    s.filo((21.3, y + 1.5), (21.3, -2.4)); s.punto((21.3, -2.4)); s.filo((11.8, -2.4), (21.3, -2.4)); fr((11.8, -2.4), (11.8, -.4)); fr((21.3, -2.4), (21.3, -.4)); s.txt((21.6, -1.7), T("tramite relè 3 (NC)", "via relay 3 (NC)"), GRIGIO, 9); s.txt((16.4, -2.12), "5,1 V" if LN == "it" else "5.1 V", GRIGIO, 9, "center")
    s.salva("5_schema_blocchi", 110)

if __name__ == "__main__":
    import subprocess, sys
    if len(sys.argv) < 2: sys.exit(max(p.wait() for p in [subprocess.Popen([sys.executable, os.path.abspath(__file__), l]) for l in ("it", "en")]))
    LN = sys.argv[1]
    for f in (alimentazione, centralina, variante_a, variante_b, blocchi): f()
