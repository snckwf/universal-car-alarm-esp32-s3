"""Contenitori dell'antifurto auto ESP32: parametri e pezzi comuni, piu' la variante A "bagagliaio". B, C, D e la vaschetta optional sono in varianti.py.
Uso: python contenitore_antifurto.py   (esporta step e stl di tutte le varianti; con a, b, c, d oppure opt solo quella)
Verifiche: verifica_contenitore.py. Assi della A: X = lunghezza (larghezza dell'auto), Y = 0 lato sedili, Y cresce verso i bagagli, Z = 0 pianale."""
import math, os, subprocess, sys
import cadquery as cq

# ---------------- forma esterna (mm) ----------------
L, PROF, ALT = 304.0, 135.0, 66.0   # ingombro esterno, piastra compresa
ANG_SED = 20.0                      # pendenza lato sedili, nello stesso verso dello schienale
ZOCCOLO = 22.0                      # tratto verticale lato bagagli, poi 45 gradi
PIASTRA = 4.0                       # piastra di base separata
FONDO, PAR = 3.0, 2.8               # fondo e pareti
Z_TAGLIO = 36.0                     # quota dove si separano base e coperchio
SM_TESTE = 6.0                      # smusso delle due testate
R_ALTO, R_BASSO, R_SED = 14.0, 16.0, 9.0   # raccordi lunghi
GIOCO = 0.35                        # gioco tra pezzi stampati

# ---------------- componenti: ingombri (mm) ----------------
BATT = (101.0, 70.0, 47.0)          # 6 V 4-4,5 Ah coricata; piu' BATT_FAST di terminali
BATT_FAST = 6.0
RIC = (94.0, 60.0, 28.5)            # ricevitore radio, dato del venditore
ESP = (63.0, 28.0, 4.8)             # DevKitC-1: 62,74 da disegno Espressif, larghezza DA VERIFICARE (cloni 25,4-28)
ESP_BAS = (64.0, 29.0, 1.6)         # basetta millefori sotto l'ESP32
ESP_ZOCC = 11.0                     # strip femmina 8,5 + plastica dei pin 2,5
LM = (43.0, 21.0, 14.0)             # LM2596, Part-DB 43 x 21
XL = (50.0, 25.0, 15.0)             # XL6009 step-up/step-down: inserzioni 48-49 x 23-23,4 x 11-14: DA VERIFICARE
MODEM = (65.0, 30.5, 6.0)           # Waveshare A7670E HAT 65 x 30,5; altezza componenti DA VERIFICARE
MODEM_SOTTO = 9.5                   # connettore a 40 poli sotto la scheda: DA VERIFICARE
RELE = (75.0, 55.0, 19.0)           # modulo a 4 rele' da 5 V: inserzioni 73-75 x 50-55 x 17-19: DA VERIFICARE COL CALIBRO
RELE_FORI = (68.0, 48.0)            # interasse dei 4 fori da 3 mm: DA VERIFICARE COL CALIBRO
ING_BAS = (68.0, 17.0, 1.6)         # basetta ingressi: zone, quadro, partitori
PIL_BAS = (28.0, 18.0, 1.6)         # basetta pilotaggi: 4 BC337 con le loro resistenze
MPU = (21.0, 16.0, 1.6); MPU_FORI = 15.24   # GY-521: DA VERIFICARE
PASSO = 5.08; POLI = (6, 5, 9)      # morsetti a innesto: B quadro/frecce/blocco, A potenza, C zone/LED/pulsante
MOR_P, MOR_H, SPINA = 12.0, 8.6, 18.0

# ---------------- posizioni ----------------
BX, BY = 27.5, 25.0                                   # angolo della batteria
TRX0, TRX1 = 129.5, 134.0                             # parete tra i due vani
RX, RY = 135.0, 20.0                                  # ricevitore
Z0 = PIASTRA + FONDO                                  # piano interno
SL_Z, SL_S, SL_ALZ = 36.2, 2.4, 3.0                   # slitta: quota, spessore, distanziali
SLX0, SLX1, SLY0 = 132.3, 284.0, 20.6
ZM = SL_Z + SL_S + SL_ALZ                             # quota di appoggio dei moduli
P_RELE, P_ESP, P_MODEM = (134.9, 26.2), (232.0, 25.2), (212.0, 56.0)   # sulla slitta
P_ING, P_PIL = (147.0, 89.0), (211.4, 26.0)
P_XL, P_LM = (145.6, 86.0), (198.6, 86.0)             # sul fondo; LM2596 girato di 90 gradi
P_MPU = (147.0, 113.6)
CONN_X, CONN_Y = 233.8, 15.8                          # basetta connettori
POM = ((14.0, 99.0), (227.0, 99.0))                   # pomelli del coperchio
POM_P = (108.0, 113.0)                                # pomello che blocca il contenitore sulla piastra
POM_D, POM_H, POM_POZZO, POM_FONDO = 16.0, 8.0, 19.0, 3.0
S_VITI = ((139.5, 100.0), (279.0, 106.0))             # viti M3 della slitta
S_APP = (279.0, 24.5)                                 # appoggio senza vite
FC_X, FC_Y = 292.0, (61.0, 105.0)                     # fermacavo
BOCCA = (63.0, 103.0, 22.0)                           # y0, y1, quota sotto il bordo del coperchio
ANT_Y = (22.0, 29.0, 36.0)                            # passaggi antenne GPS, GSM, 433 MHz
TOE_X = (32.0, 100.0, 170.0, 220.0, 283.0)            # linguette del coperchio
CLAW_X = (55.0, 150.0, 268.0); CLAW_W = 24.0          # ganci della piastra
CIN = ((0, 50.0), (1, 16.0)); CIN_W, CIN_P = 30.0, 18.0  # sedi cinghie 25 mm: (lato, y0)
F_M3, F_M4 = 4.1, 5.6                                 # fori per inserti a caldo
T, C = math.tan(math.radians(ANG_SED)), math.cos(math.radians(ANG_SED))

def box(x0, x1, y0, y1, z0, z1): return cq.Workplane("XY").box(x1-x0, y1-y0, z1-z0, centered=False).translate((x0, y0, z0))
def cil(x, y, z0, z1, d): return cq.Workplane("XY", origin=(x, y, z0)).circle(d/2).extrude(z1-z0)
def asola_y(x, y, z0, z1, d, k): return cil(x, y, z0, z1, d).union(cil(x, y-k, z0, z1, d)).union(box(x-d/2, x+d/2, y-k, y, z0, z1))   # foro allungato verso i sedili
def yz(pts, x0, x1): return cq.Workplane("YZ", origin=(x0, 0, 0)).polyline(pts).close().extrude(x1-x0)
def sed(off, z): return z*T + off/C                                  # y del lato sedili a distanza off dalla faccia
def bag(off, z): return min(PROF-off, PROF+ZOCCOLO-z-off*math.sqrt(2))  # y del lato bagagli
def tondo(w, r, sel="|Z"): return w.edges(sel).fillet(r)

def guscio(off, z0):
    """Solido pieno della forma, rientrato di off."""
    zt = ALT-off; zs = ZOCCOLO-off*(math.sqrt(2)-1)
    w = yz([(sed(off, z0), z0), (PROF-off, z0), (PROF-off, zs), (bag(off, zt), zt), (sed(off, zt), zt)], off, L-off)
    def lungo(y, z, r):
        nonlocal w
        w = w.edges(cq.selectors.BoxSelector((L/2-2, y-1, z-1), (L/2+2, y+1, z+1))).fillet(r)
    lungo(bag(off, zt), zt, R_ALTO-off); lungo(PROF-off, zs, R_BASSO-off); lungo(sed(off, zt), zt, R_SED-off)
    s = SM_TESTE-off*(2-math.sqrt(2))
    for f in ("<X", ">X"):                                          # smusso delle testate, tranne il bordo sul pianale
        es = [e for e in w.faces(f).edges().vals() if e.Center().z > z0+.01]
        w = w.newObject(es).chamfer(s)
    return w

V_FONDO = ((P_XL[0]+39, P_XL[1]+XL[1]+3.4), (P_LM[0]-3.4, P_LM[1]+35))
def sede_fondo(x, y, X, Y):
    """Appoggi agli angoli e due denti sul lato y basso: la basetta si infila sotto i denti e si ferma con una vite."""
    o = [box(*sorted((cx, cx+sx*3.5)), *sorted((cy, cy+sy*3.5)), Z0, Z0+3) for cx, sx in ((x, 1), (x+X, -1)) for cy, sy in ((y, 1), (y+Y, -1))]
    for a in (x+.8, x+X-6.8): o.append(yz([(y-2.3, Z0), (y-.5, Z0), (y-.5, Z0+5), (y+.9, Z0+6.2), (y+.9, Z0+7), (y-2.3, Z0+7)], a, a+6))
    return o

def base():
    est = guscio(0, 0); inn = guscio(PAR, Z0)
    fetta = box(-5, L+5, -5, PROF+5, PIASTRA, Z_TAGLIO)
    b = est.intersect(fetta).cut(inn)
    agg = []                                                        # aggiunte interne, tagliate sulla sagoma
    agg.append(box(TRX0, TRX1, 0, PROF, Z0, SL_Z))                  # parete batteria / elettronica
    agg.append(tondo(box(TRX0, 144, 92, 108, Z0, SL_Z), 3))         # colonna vite slitta
    agg.append(cil(*S_VITI[1], Z0, SL_Z, 9.5)); agg.append(cil(*S_APP, Z0, SL_Z, 8))
    agg.append(tondo(box(229.8, 233, 32, 66, Z0, SL_Z), 1.2))       # appoggio centrale
    for x, y in POM: agg.append(cil(x, y, Z0, Z_TAGLIO, 13))
    # batteria: riscontri lato terminali e passanti per la fascia a strappo da 20 mm
    for y0 in (BY-1, BY+BATT[1]-11): agg.append(tondo(box(BX-4, BX-.6, y0, y0+12, Z0, Z0+16), 1.2))
    for y0, y1 in ((BY-9.5, BY-.8), (BY+BATT[1]+.8, BY+BATT[1]+9.5)):
        p = box(64, 94, y0, y1, Z0, Z0+13); agg.append(p.edges("|X and >Z").chamfer(2).cut(box(67.5, 90.5, y0+3, y1-2.6, Z0, Z0+20)).cut(box(67.5, 90.5, y0-1, y1+1, Z0, Z0+5)))
    # ricevitore: bordi bassi
    for x0, x1, y0, y1 in ((RX+10, RX+30, RY+60.6, RY+63.4), (RX+64, RX+84, RY+60.6, RY+63.4), (RX+10, RX+30, RY-3.4, RY-.6), (RX+64, RX+84, RY-3.4, RY-.6)):
        agg.append(box(x0, x1, y0, y1, Z0, Z0+9).edges("|X and >Z").fillet(1))
    # convertitori sul fondo: due denti da una parte, una vite M3 con la testa sul bordo dall'altra
    for x, y, X, Y in ((*P_XL, XL[0], XL[1]), (*P_LM, LM[1], LM[0])): agg += sede_fondo(x, y, X, Y)
    for x, y in V_FONDO: agg.append(cil(x, y, Z0, Z0+4.4, 6.4))
    # basetta connettori: 4 colonnine
    for y in (CONN_Y+3.5, CONN_Y+CONN_LY/2, CONN_Y+CONN_LY-3.5): agg.append(cil(CONN_X+3.8, y, Z0, Z0+6, 7))
    agg.append(tondo(box(CONN_X+16, CONN_X+20, CONN_Y+2, CONN_Y+CONN_LY-2, Z0, Z0+6), 1))
    # MPU6050
    for s in (-1, 1): agg.append(cil(P_MPU[0]+MPU[0]/2+s*MPU_FORI/2, P_MPU[1]+2.8, Z0, Z0+6, 7))
    agg.append(box(P_MPU[0]+4, P_MPU[0]+17, P_MPU[1]+12.5, P_MPU[1]+15.5, Z0, Z0+6))
    # fermacavo
    for y in FC_Y: agg.append(cil(FC_X, y, Z0, Z0+8, 8.5))
    for x in (FC_X-3, FC_X+3): agg.append(yz([(FC_Y[0]+5, Z0), (FC_Y[1]-5, Z0), (FC_Y[1]-5, Z0+1.2), (FC_Y[0]+5, Z0+1.2)], x-.6, x+.6))
    # tetto delle sedi cinghie e sede del gancio centrale
    for lato, y0 in CIN:
        x0, x1 = (0, CIN_P+2.6) if lato == 0 else (L-CIN_P-2.6, L)
        agg.append(box(x0, x1, y0-9.8, y0+CIN_W+3, PIASTRA, 14.6))
    agg.append(asola_y(*POM_P, PIASTRA, 14, 17, 6.6))
    for x in CLAW_X:
        a, d = x-CLAW_W/2-3, x+CLAW_W/2+3
        agg.append(yz([(sed(.5, PIASTRA), PIASTRA), (sed(9.3, PIASTRA), PIASTRA), (sed(9.3, 15), 15), (sed(2.5, 21), 21), (sed(.5, 21), 21)], a, d))
    sag = est.intersect(fetta)
    for a in agg: b = b.union(a.intersect(sag))
    tg = []
    for x, y in S_VITI: tg.append(cil(x, y, SL_Z-7.5, SL_Z+1, F_M3))
    for y in FC_Y: tg.append(cil(FC_X, y, Z0+.8, Z0+9, F_M3))
    for x, y in V_FONDO: tg.append(cil(x, y, Z0-1.5, Z0+5, 2.5))
    for y in (CONN_Y+3.5, CONN_Y+CONN_LY-3.5): tg.append(cil(CONN_X+3.8, y, Z0-1.5, Z0+7, 2.5))
    for s in (-1, 1): tg.append(cil(P_MPU[0]+MPU[0]/2+s*MPU_FORI/2, P_MPU[1]+2.8, Z0-1.5, Z0+7, 2.5))
    for x, y in POM: tg += [cil(x, y, Z_TAGLIO-12, Z_TAGLIO+1, F_M4), cil(x, y, Z_TAGLIO-2.5, Z_TAGLIO+1, 8.6)]
    tg += [asola_y(*POM_P, 0, 10.5, 10.8, 6.6), cil(*POM_P, 0, 20, 4.6)]
    for lato, y0 in CIN:
        x0, x1 = (-1, CIN_P) if lato == 0 else (L-CIN_P, L+1)
        tg.append(box(x0, x1, y0-7.4, y0+CIN_W+.8, 0, 12))
    for x in TOE_X:                                                 # finestre delle linguette del coperchio
        tg.append(yz([(sed(-2, 26.6), 26.6), (sed(3.2, 25.6), 25.6), (sed(3.2, 33), 33), (sed(.2, 30.9), 30.9), (sed(-2, 30.9), 30.9)], x-13.5, x+13.5))
    for x in CLAW_X:
        a, d = x-CLAW_W/2-.4, x+CLAW_W/2+.4
        tg.append(yz([(-5, 0), (sed(2.95, 0), 0), (sed(2.95, 15.2), 15.2), (sed(-1, 17.4), 17.4), (-5, 16.5)], a, d))
        tg.append(yz([(sed(2, 7.2), 7.2), (sed(6.9, 11.5), 11.5), (sed(6.9, 15.2), 15.2), (sed(2, 15.2), 15.2)], a, d))
    tg.append(box(L-PAR-6, L+1, BOCCA[0], BOCCA[1], Z0, Z_TAGLIO+1))
    for y in ANT_Y: tg += [box(L-PAR-6, L+1, y-2.2, y+2.2, Z_TAGLIO-3, Z_TAGLIO+1), cq.Workplane("YZ", origin=(L-PAR-6, y, Z_TAGLIO-3)).circle(2.2).extrude(PAR+8)]
    tg.append(box(TRX0-1, TRX1+1, 84, 90, Z_TAGLIO-9, Z_TAGLIO+2))  # passaggio cavi della batteria
    # orientamento del sensore: freccia verso il muso dell'auto (lato sedili)
    xf, yf = P_MPU[0]+31, P_MPU[1]+9
    tg.append(cq.Workplane("XY", origin=(0, 0, Z0-.6)).polyline([(xf-1.2, yf+8), (xf+1.2, yf+8), (xf+1.2, yf-1), (xf+4, yf-1), (xf, yf-8), (xf-4, yf-1), (xf-1.2, yf-1)]).close().extrude(2))
    tg.append(cq.Workplane("XY", origin=(xf+19, yf, Z0-.6)).text("MUSO", 6, 2, combine=False, font="Arial", kind="bold"))
    for t in tg: b = b.cut(t)
    return b

def coperchio():
    est = guscio(0, 0); inn = guscio(PAR, Z0)
    fetta = box(-5, L+5, -5, PROF+5, Z_TAGLIO, ALT+5)
    c = est.intersect(fetta).cut(inn); zi = ALT-PAR
    dentro = inn.intersect(fetta)
    agg = [box(TRX0, TRX0+2.1, 0, PROF, Z_TAGLIO+.5, zi+1)]         # paratia sopra la parete: porta il carico appoggiato
    agg += [box(x-1.2, x+1.2, 0, PROF, zi-3.4, zi+1) for x in (30, 62, 96, 165, 200, 230, 262)]
    agg += [box(3, L-3, y-1.2, y+1.2, zi-3.4, zi+1) for y in (40, 64)]
    for x in (46, 112, 150, 180, 206, 256, 280):                # nervature lungo la faccia inclinata
        agg.append(yz([(bag(PAR-.5, 58), 58), (bag(PAR+1.8, 58), 58), (bag(PAR+1.8, 43), 43), (bag(PAR-.5, 40.5), 40.5)], x-1.2, x+1.2))
    for x, y in POM: agg.append(cil(x, y, Z_TAGLIO, ALT, POM_POZZO+4))
    sopra = box(P_RELE[0]-2, P_RELE[0]+RELE[0]+1.5, P_RELE[1]-3, P_RELE[1]+RELE[1]+3, zi-6, zi-1.2)   # nervature basse sopra i rele'
    for k, a in enumerate(agg): c = c.union((a if k == 0 else a.cut(sopra)).intersect(dentro))
    # bordino che entra nella base, davanti e a sinistra
    for x0, x1 in ((34, 122), (148, 212), (248, 270)):
        c = c.union(yz([(bag(PAR-.6, 41.5), 41.5), (bag(PAR+GIOCO, 41.5)-.1, 41.5), (bag(PAR+2.2, 38.5), 38.5), (bag(PAR+2.2, 38.5), 33), (bag(PAR+GIOCO, Z_TAGLIO)-.2, 33), (bag(PAR+GIOCO, Z_TAGLIO), Z_TAGLIO), (bag(PAR-.6, Z_TAGLIO), Z_TAGLIO)], x0, x1))
    xz = cq.Workplane("XZ", origin=(0, 78, 0)).polyline([(PAR-.6, 41.5), (PAR+GIOCO, 41.5), (PAR+2.2, 38.5), (PAR+2.2, 33), (PAR+GIOCO, 33), (PAR+GIOCO, Z_TAGLIO), (PAR-.6, Z_TAGLIO)]).close().extrude(44)
    c = c.union(xz)
    # linguette lato sedili: larghe 26, base spessa 3 e raccordata alla parete
    for x in TOE_X:
        g = yz([(sed(PAR-1, 44), 44), (sed(PAR+3.1, 39.5), 39.5), (sed(PAR+3.1, 27.4), 27.4), (sed(PAR+GIOCO, 27.9), 27.9), (sed(.6, 28.9), 28.9), (sed(.6, 30.1), 30.1), (sed(PAR+GIOCO, 32.2), 32.2), (sed(PAR+GIOCO, Z_TAGLIO), Z_TAGLIO), (sed(PAR-1, Z_TAGLIO), Z_TAGLIO)], x-13, x+13)
        c = c.union(g)
    # bordo che copre l'uscita dei cavi
    c = c.union(box(L-PAR, L, BOCCA[0]+.5, BOCCA[1]-.5, BOCCA[2], Z_TAGLIO+1).edges("|X and <Z").fillet(3))
    for x, y in POM:
        c = c.cut(cil(x, y, Z_TAGLIO+POM_FONDO, ALT+5, POM_POZZO)).cut(cil(x, y, Z_TAGLIO-1, ALT, 4.6))
    c = c.cut(box(TRX0-1, TRX0+4, 82, 92, Z_TAGLIO-1, Z_TAGLIO+7))  # passaggio cavi della batteria
    # sfiati del vano batteria: fessure a 45 gradi verso il basso
    for y in (38, 60):
        for z in (45, 50.5, 56):
            c = c.cut(box(-8, 8, y, y+16, -1, 1).rotate((0, 0, 0), (0, 1, 0), -45).translate((PAR/2, 0, z)))
    return c

# ---------------- moduli: impronta e montaggio su una piastra, uguali per tutte le varianti ----------------
DIM = {"LM2596": LM, "XL6009": XL, "ESP32-S3": ESP_BAS, "modem": MODEM, "modulo rele'": RELE, "basetta ingressi": ING_BAS, "basetta pilotaggi": PIL_BAS, "MPU6050": MPU}
FASCETTE = {"LM2596": (.5,), "XL6009": (.5,), "ESP32-S3": (.27, .7), "modem": (.23, .77), "basetta ingressi": (.27, .75), "basetta pilotaggi": (.5,)}
def impronta(n, r): return DIM[n][1::-1] if r % 180 else DIM[n][:2]
def gira(w, n, x, y, z, r):
    """Dal disegno locale (angolo in 0,0) alla posizione: x, y = angolo basso dell'impronta ruotata."""
    X, Y = DIM[n][:2]; dx, dy = {0: (0, 0), 90: (Y, 0), 180: (X, Y), 270: (0, X)}[r]
    return w.rotate((0, 0, 0), (0, 0, 1), r).translate((x+dx, y+dy, z))

def sedi(pos, zp, sp=SL_S):
    """Per i moduli in pos {nome: (x, y, gradi)} su una piastra con faccia superiore zp: (pezzi da aggiungere, tagli)."""
    a, t = [], []; g = .6
    for n, (x, y, r) in pos.items():
        X, Y = impronta(n, r)
        if n in ("modulo rele'", "MPU6050"):                            # colonnine con foro per viti autofilettanti
            pt = [(RELE[0]/2+i*RELE_FORI[0]/2, RELE[1]/2+j*RELE_FORI[1]/2) for i in (-1, 1) for j in (-1, 1)] if n != "MPU6050" else [(MPU[0]/2+i*MPU_FORI/2, 2.8) for i in (-1, 1)]
            for px, py in pt:
                a.append(gira(cil(px, py, -.2, SL_ALZ, 7 if n != "MPU6050" else 5.4), n, x, y, zp, r)); t.append(gira(cil(px, py, -sp-1, SL_ALZ+1, 2.5), n, x, y, zp, r))
            if n == "MPU6050": a.append(gira(box(4, 17, 12.5, 15.5, -.2, SL_ALZ), n, x, y, zp, r))
            continue
        h = MODEM_SOTTO+.5 if n == "modem" else SL_ALZ
        for cx, sx in ((x, 1), (x+X, -1)):
            for cy, sy in ((y, 1), (y+Y, -1)): a.append(box(*sorted((cx-sx*g, cx+sx*4)), *sorted((cy-sy*g, cy+sy*4)), zp-.2, zp+h))
        for f in FASCETTE[n]:                                           # asole per fascette da 2,5 mm, a cavallo del lato corto
            for k in (0, 1):
                if r % 180: q = x-2.6 if k == 0 else x+X+.9; t.append(box(q, q+1.7, y+Y*f-1.8, y+Y*f+1.8, zp-sp-1, zp+1))
                else: q = y-2.6 if k == 0 else y+Y+.9; t.append(box(x+X*f-1.8, x+X*f+1.8, q, q+1.7, zp-sp-1, zp+1))
    return a, t

POS_A = {"modulo rele'": (*P_RELE, 180), "ESP32-S3": (*P_ESP, 0), "modem": (*P_MODEM, 0), "basetta ingressi": (*P_ING, 0), "basetta pilotaggi": (*P_PIL, 90)}
def slitta():
    yb = lambda z: bag(PAR+2.9, z)
    s = tondo(box(SLX0, SLX1, SLY0, yb(SL_Z+SL_S), SL_Z, SL_Z+SL_S), 3)
    s = s.union(box(SLX1-6, P_ESP[0]+ESP_BAS[0]-1, SLY0+3, P_ESP[1]+ESP_BAS[1]+1, SL_Z, SL_Z+SL_S))
    for x, y in (POM[1],): s = s.cut(box(x-12.6, x+12.6, y-12.4, 130, SL_Z-1, SL_Z+5).edges("|Z and <Y").fillet(5))
    a, t = sedi(POS_A, SL_Z+SL_S)
    for w in a: s = s.union(w)
    s = s.union(box(230.4, 231.4, 28, 50, SL_Z+SL_S-.2, SL_Z+SL_S+6))   # sponda tra pilotaggi ed ESP32
    for w in t: s = s.cut(w)
    for x, y in S_VITI: s = s.cut(cil(x, y, SL_Z-1, SL_Z+5, 3.4))
    s = s.cut(tondo(box(278.4, 290, 57, 97, SL_Z-1, SL_Z+5), 1.5))      # passaggio dei fili verso il piano sotto
    s = s.cut(tondo(box(120, 136.5, 88.5, 94, SL_Z-1, SL_Z+5), 1))
    return s

def piastra():
    p = guscio(0, 0).intersect(box(-5, L+5, -5, PROF+5, 0, PIASTRA))
    for x in CLAW_X:
        a, d = x-CLAW_W/2, x+CLAW_W/2
        p = p.union(yz([(sed(0, 2), 2), (sed(2.6, 2), 2), (sed(2.6, 8), 8), (sed(5.8, 11.3), 11.3), (sed(5.8, 12.4), 12.4), (sed(2.6, 13.8), 13.8), (sed(1, 13.8), 13.8), (sed(0, 12.6), 12.6)], a, d))
    p = p.union(cil(*POM_P, PIASTRA-1, 10.1, 10)).cut(cil(*POM_P, 1.2, 11, F_M4))
    for lato, y0 in CIN:
        X = (lambda a, b: (a, b)) if lato == 0 else (lambda a, b: (L-b, L-a))
        rial = box(*X(0, 11), y0, y0+CIN_W, 0, 8.4).edges("|Y").edges(">Z").fillet(2.2).intersect(guscio(0, 0))
        p = p.union(rial).cut(box(*X(-1, 11.2), y0+1.2, y0+CIN_W-1.2, -1, 2.6)).cut(tondo(box(*X(11, 16), y0+1.2, y0+CIN_W-1.2, -1, 9), 1.5))
    return p

def ponticello():
    """Traversa sopra la batteria: allarga l'appoggio della fascia a strappo."""
    p = box(50, 108, BY+3, BY+BATT[1]-3, 54, 57.8).edges("|Z").fillet(6).edges(">Z").chamfer(1)
    return p.cut(box(68, 90, 0, PROF, 55.8, 60))

def fermacavo():
    f = box(FC_X-6, FC_X+6, FC_Y[0]-5, FC_Y[1]+5, Z0+8.2, Z0+13).edges("|Z").fillet(4).edges(">Z").fillet(1)
    for x in (FC_X-4.4, FC_X, FC_X+4.4): f = f.union(box(x-.7, x+.7, FC_Y[0]+6, FC_Y[1]-6, Z0+7, Z0+9))
    for y in FC_Y: f = f.cut(cil(FC_X, y, 0, 40, 3.4))
    return f

def pomello(x=0, y=0, z=0):
    k = cq.Workplane("XY").circle(POM_D/2).extrude(POM_H).faces(">Z or <Z").edges().chamfer(.8)
    for i in range(8): a = math.radians(45*i); k = k.cut(cq.Workplane("XY").center(9.1*math.cos(a), 9.1*math.sin(a)).circle(2.2).extrude(POM_H))
    k = k.cut(cq.Workplane("XY").circle(2.1).extrude(POM_H)).cut(cq.Workplane("XY", origin=(0, 0, POM_H-3.4)).polygon(6, 7.2/math.cos(math.pi/6)).extrude(5))
    return k.translate((x, y, z))

CONN_LY = sum(POLI)*PASSO+2*1.0+3.0
def morsetti():
    """(y0, larghezza) dei tre connettori."""
    y = CONN_Y+1.5; o = []
    for n in POLI: o.append((y, n*PASSO)); y += n*PASSO+1
    return o

V, G, N, S, BL = "#2f7d4f", "#c3c7cc", "#23272b", "#d9dce0", "#1f5fae"
def disegno(n):
    """Ingombro del modulo con l'angolo in (0, 0); z = 0 e' la faccia inferiore della sua scheda (per il modem la piastra + MODEM_SOTTO)."""
    b = lambda d, z=0: box(0, d[0], 0, d[1], z, z+1.6)
    if n == "LM2596": return [(b(LM), BL), (box(15, 27, 5, 17, 1.6, 9), N), (cil(7, 11, 1.6, 13, 8), G), (cil(36, 11, 1.6, 13, 8), G), (box(17, 27, .6, 4.6, 1.6, LM[2]), "#2463cf")]
    if n == "XL6009": return [(b(XL), "#b3202a"), (box(12, 24, 3, 15, 1.6, 9), N), (box(27, 39, 9, 21, 1.6, 9), N), (cil(6.5, 13, 1.6, 13, 8), G), (cil(44, 13, 1.6, 13, 8), G), (box(27, 37, 1, 5, 1.6, XL[2]), "#2463cf")]
    if n == "ESP32-S3":
        z = 1.6+ESP_ZOCC
        return [(b(ESP_BAS), V), (box(3, 60, .8, 3.3, 1.6, z), N), (box(3, 60, 25.7, 28.2, 1.6, z), N), (box(0, 63, .5, 28.5, z, z+1.6), "#22262b"), (box(7, 25, 5.5, 23.5, z+1.6, z+4.8), G), (box(56.5, 64, 4, 13, z+1.6, z+4.8), S), (box(56.5, 64, 16, 25, z+1.6, z+4.8), S)]
    if n == "modem": return [(b(MODEM), BL), (box(8, 58, 1, 6, -8.5, 0), N), (box(18, 42, 5, 29, 1.6, 4.2), G), (box(45, 60, 10, 24, 1.6, 3.2), S), (cil(8, 24, 1.6, 4, 3), "#d9b44a"), (cil(13, 24, 1.6, 4, 3), "#d9b44a")]
    if n == "modulo rele'":                                             # morsetti a vite sul lato y = 0
        m = (RELE[0]-4*17.6)/2; fx, fy = [(RELE[i]-RELE_FORI[i])/2 for i in (0, 1)]; pc = b(RELE)
        for x in (fx, RELE[0]-fx):
            for y in (fy, RELE[1]-fy): pc = pc.cut(cil(x, y, -1, 3, 3.1))
        o = [(pc, "#1b2a4a")]
        for i in range(4):
            x = m+17.6*i+1; o += [(box(x+.2, x+15.4, 6.8, 15.5, 1.6, 11.6), "#2e8f57"), (box(x, x+15.6, 17, 36.2, 1.6, RELE[2]), "#2463cf"), (box(x+5, x+9.6, 40, 46.6, 1.6, 5.2), N)]
        return o+[(box(25, 41, 50.5, 53, 1.6, 10), N)]
    if n == "basetta ingressi": return [(b(ING_BAS), V)]+[(box(4+8*i, 7+8*i, 3, 10, 1.6, 4.4), "#c9a26b") for i in range(8)]
    if n == "basetta pilotaggi": return [(b(PIL_BAS), V)]+[(box(2.2+6.4*i, 6.8+6.4*i, 10.5, 14.5, 1.6, 7), N) for i in range(4)]+[(box(3+3*i, 4.8+3*i, 2.5, 8, 1.6, 3.8), "#c9a26b") for i in range(8)]
    if n == "MPU6050": return [(b(MPU), BL), (box(8.5, 12.5, 6, 10, 1.6, 2.6), N)]

def montati(pos, zp):
    """Moduli su una piastra con faccia superiore zp: nome -> [(solido, colore)]."""
    return {n: [(gira(w, n, x, y, zp+(MODEM_SOTTO+.5 if n == "modem" else SL_ALZ), r), c) for w, c in disegno(n)] for n, (x, y, r) in pos.items()}

def connettori(cx, cy, zc):
    """Basetta con i tre connettori a innesto (lato spine verso +X) e le spine."""
    cc = [(box(cx, cx+22, cy, cy+CONN_LY, zc, zc+1.6), V)]; sp = []; y = cy+1.5
    for n in POLI:
        w = n*PASSO; cc.append((box(cx+10, cx+22, y, y+w, zc+1.6, zc+1.6+MOR_H), "#3d9a50")); sp.append((box(cx+22.2, cx+22+SPINA, y+.2, y+w-.2, zc+1.6, zc+1.6+15), "#4fb364")); y += w+1
    return cc, sp

def ricevitore(): return [(tondo(box(RX, RX+RIC[0], RY, RY+RIC[1], Z0, Z0+RIC[2]), 3), "#e6e8ea")]   # optional

def componenti():
    """Ingombri nelle posizioni di montaggio: nome -> [(solido, colore)]. Il ricevitore optional e' a parte."""
    r = {}
    r["batteria"] = [(tondo(box(BX, BX+BATT[0], BY, BY+BATT[1], Z0, Z0+BATT[2]), 1.5, "|X"), "#3b4048"), (box(BX-BATT_FAST, BX, BY+14, BY+20, Z0+20, Z0+21), "#c0392b"), (box(BX-BATT_FAST, BX, BY+50, BY+56, Z0+20, Z0+21), "#9aa0a6")]
    r.update(montati({"XL6009": (*P_XL, 0), "LM2596": (*P_LM, 90)}, Z0)); r.update(montati(POS_A, SL_Z+SL_S)); r.update(montati({"MPU6050": (*P_MPU, 0)}, Z0+3))
    r["basetta connettori"], r["spine"] = connettori(CONN_X, CONN_Y, Z0+6)
    r["fascia"] = [(yz([(BY-6.2, Z0+5.3), (BY-3.7, Z0+5.3), (BY-3.7, Z0+14), (BY-2, 40), (BY-.2, 54.2), (BY+2.8, 55.9), (BY+67.2, 55.9), (BY+BATT[1]+.2, 54.2), (BY+BATT[1]+2, 40), (BY+BATT[1]+4.1, Z0+14), (BY+BATT[1]+4.1, Z0+5.3), (BY+BATT[1]+6.6, Z0+5.3), (BY+BATT[1]+6.6, Z0+14), (BY+BATT[1]+3.6, 40), (BY+BATT[1]+1.8, 54.8), (BY+66, 57.6), (BY+4, 57.6), (BY-1.4, 54.8), (BY-3.6, 40), (BY-6.2, Z0+14)], 69, 89), "#15181c")]
    return r

M_VITE = "#8a9097"
def vite(x, y, z, l, d, dt, ht): return cil(x, y, z-l, z, d).union(cil(x, y, z, z+ht, dt))
def viti_rele(x, y, r, zp): return [(gira(vite(RELE[0]/2+i*RELE_FORI[0]/2, RELE[1]/2+j*RELE_FORI[1]/2, SL_ALZ+1.6, 7.5, 2.5, 5.4, 2), "modulo rele'", x, y, zp, r), M_VITE) for i in (-1, 1) for j in (-1, 1)]
def tappino_a():
    """Chiude il passaggio dell'antenna del ricevitore quando il ricevitore non c'e'."""
    y, x = ANT_Y[2], L-PAR; k = lambda d, a, b: cq.Workplane("YZ", origin=(a, y, Z_TAGLIO-3)).circle(d/2).extrude(b-a).union(box(a, b, y-d/2, y+d/2, Z_TAGLIO-3, Z_TAGLIO-.2))
    return k(4.1, x-.2, x+PAR).union(k(7.5, x-1.9, x-.2))

def viteria():
    M, O = M_VITE, "#d9b44a"
    r = {"viti slitta": [(vite(x, y, SL_Z+SL_S, 8, 3, 5.5, 2.5), M) for x, y in S_VITI], "viti fermacavo": [(vite(FC_X, y, Z0+13, 12, 3, 5.5, 2.5), M) for y in FC_Y],
         "viti pomelli": [(cq.Workplane("XY", origin=(x, y, z)).polygon(6, 8).extrude(2.8).union(cil(x, y, z-16, z, 4)), M) for x, y, z in [(*p, Z_TAGLIO+POM_FONDO+4.6) for p in POM]],
         "vite piastra": [(cq.Workplane("XY", origin=(*POM_P, 14+4.6)).polygon(6, 8).extrude(2.8).union(cil(*POM_P, 14+4.6-14, 14+4.6, 4)), M)],
         "viti sensore e connettori": [(vite(P_MPU[0]+MPU[0]/2+s*MPU_FORI/2, P_MPU[1]+2.8, Z0+7.6, 7, 2.5, 5, 2), M) for s in (-1, 1)]+[(vite(CONN_X+3.8, y, Z0+7.6, 7, 2.5, 5, 2), M) for y in (CONN_Y+3.5, CONN_Y+CONN_LY-3.5)]}
    r["viti rele'"] = viti_rele(*POS_A["modulo rele'"], SL_Z+SL_S)
    r["viti convertitori"] = [(vite(x, y, Z0+4.7, 6, 2.5, 5.4, 2), M) for x, y in V_FONDO]
    r["inserti"] = [(cil(x, y, SL_Z-6, SL_Z, 4.6).cut(cil(x, y, 0, 60, 3)), O) for x, y in S_VITI]+[(cil(FC_X, y, Z0+2.2, Z0+8, 4.6).cut(cil(FC_X, y, 0, 60, 3)), O) for y in FC_Y]+[(cil(x, y, Z_TAGLIO-8.7, Z_TAGLIO-2.7, 6).cut(cil(x, y, 0, 60, 4)), O) for x, y in POM]+[(cil(*POM_P, 4, 10, 6).cut(cil(*POM_P, 0, 60, 4)), O)]
    r["anelli"] = [(cil(x, y, Z_TAGLIO-1.7, Z_TAGLIO-.2, 6.6).cut(cil(x, y, 0, 60, 4)), "#15181c") for x, y in POM]
    return r

QUI = os.path.dirname(os.path.abspath(__file__)); CACHE = os.path.join(QUI, "cache")
CARTELLE = {"a": "a_bagagliaio", "b": "b_sottopiano", "c": "c_tonda", "d": "d_due_pezzi", "opt": "optional_telecomando"}
def carica(v="a"):
    """Rilegge i pezzi gia' generati (piu' veloce per verifiche e render)."""
    d = os.path.join(CACHE, CARTELLE[v]); return {f[:-5]: cq.Workplane(obj=cq.Shape.importBrep(os.path.join(d, f))) for f in sorted(os.listdir(d)) if f.endswith(".brep")}

def pezzi():
    return {"base": base(), "coperchio": coperchio(), "slitta": slitta(), "piastra": piastra(), "ponticello": ponticello(), "fermacavo": fermacavo(), "tappino": tappino_a()}

def da_stampare(n, w):
    if n.startswith("coperchio") or n == "fermacavo" or (n == "staffa" and w.val().BoundingBox().ymin < -40): w = w.rotate((0, 0, 0), (1, 0, 0), 180)
    if n == "tappino": w = w.rotate((0, 0, 0), (0, 1, 0), -90) if w.val().BoundingBox().xmin > 290 else w.rotate((0, 0, 0), (1, 0, 0), 90)
    b = w.val().BoundingBox(); return w.translate((-(b.xmin+b.xmax)/2, -(b.ymin+b.ymax)/2, -b.zmin))

def esporta(v):
    if v == "a": P, pom = pezzi(), [(x, y, Z_TAGLIO+POM_FONDO) for x, y in POM]+[(*POM_P, 14)]
    else: import varianti; P, pom = varianti.pezzi(v), varianti.pomelli(v)
    if pom: P["pomello"] = pomello()
    def cart(t): d = os.path.join(QUI, "..", t, CARTELLE[v]); os.makedirs(d, exist_ok=True); return d
    d = os.path.join(CACHE, CARTELLE[v]); os.makedirs(d, exist_ok=True)
    for f in os.listdir(d): os.remove(os.path.join(d, f))
    a = cq.Assembly(name=CARTELLE[v])
    for n, w in P.items():
        w.val().exportBrep(os.path.join(d, n+".brep")); b = w.val().BoundingBox()
        print(f"{v} {n:20s} solidi {len(w.solids().vals())} valido {w.val().isValid()}  {b.xlen:.1f} x {b.ylen:.1f} x {b.zlen:.1f}  {w.val().Volume()/1000:.1f} cm3", flush=True)
        cq.exporters.export(w, os.path.join(cart("step"), n+".step")); cq.exporters.export(da_stampare(n, w), os.path.join(cart("stl"), n+".stl"), tolerance=.04, angularTolerance=.12)
        if n != "pomello": a.add(w, name=n, color=cq.Color(1, .55, .2))
    for i, p in enumerate(pom): a.add(pomello(*p), name=f"pomello_{i+1}", color=cq.Color(.25, .27, .3))
    if v != "opt": a.save(os.path.join(cart("step"), "assieme.step"))

if __name__ == "__main__":
    q = sys.argv[1:] or list(CARTELLE)
    if len(q) == 1: esporta(q[0])
    else: sys.exit(max(p.wait() for p in [subprocess.Popen([sys.executable, "-W", "ignore", os.path.abspath(__file__), v]) for v in q]))
