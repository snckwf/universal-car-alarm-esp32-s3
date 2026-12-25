"""Varianti B "sottopiano", C "tonda", D "in due pezzi" e vaschetta optional del ricevitore. Moduli, viti e giochi da contenitore_antifurto.py.
Uso: python contenitore_antifurto.py b   (oppure c, d, opt)
Assi: Z = 0 pavimento del vano. B e D: angolo esterno in 0, 0, connettori verso +X. C: centro del foro in 0, 0."""
import math
import cadquery as cq
import contenitore_antifurto as K
from contenitore_antifurto import box, cil, tondo, GIOCO, PASSO, BATT, BATT_FAST, SL_S, SL_ALZ, POM_FONDO, POM_POZZO, F_M3, F_M4

# ---------------- parametri comuni (mm) ----------------
PAR, FONDO, TETTO = 2.8, 2.6, 2.8
PIEDI = 4.0                  # piedini di B e C: l'acqua del pozzetto passa sotto
SOTTO = 5.0                  # aria tra fondo e piastra elettronica
R_ANG = 14.0                 # raccordo degli angoli verticali
R_TETTO = 5.0                # raccordo del bordo superiore
FORO_RUOTA = 10.5            # vite del fissaggio originale della ruota: MISURARE SULL'AUTO
VASC_FORI, VASC_Z = 60.0, 20.0   # attacco della vaschetta: due viti M3 a questo interasse e a questa altezza sul fondo
FORO_CAVO = 6.0              # uscita del cavo del ricevitore, chiusa da un tappino
# ---------------- piastra elettronica di B e D: coordinate dall'angolo interno del vano ----------------
VX, VY = 198.0, 131.5        # vano elettronica
POS_E = {"modem": (5.5, 3, 0), "modulo rele'": (5.5, 41.5, 0), "ESP32-S3": (5.5, 100, 0), "basetta ingressi": (83, 3, 90), "basetta pilotaggi": (104, 3.5, 0),
         "MPU6050": (105, 27, 0), "LM2596": (83, 75.5, 0), "XL6009": (83, 101, 0)}
E_CONN = (138.0, 12.4)
E_VITI = ((75.0, 29.0), (75.0, 103.0), (184.0, 27.0), (184.0, 104.5))
E_APP = ((12, 37.4), (113, 60), (130, 113), (149, 65), (149, 20), (149, 112), (113, 24.5))
E_COL = ((75.4, 18.0), (74.8, 114.0), (130.6, 86.0))     # colonne del coperchio che poggiano sulla piastra
E_POM = ((VX-9.4, 9.4), (VX-9.4, VY-9.4))
E_USCITA = (45.0, 87.0, 12.0)                            # y0, y1, altezza dell'uscita cavi
# ---------------- B ----------------
B_ALT, B_S = 58.0, 38.0      # altezza totale con i piedini, quota di separazione
B_BAT = (7.0, 14.0)          # batteria coricata, terminali verso y alto
B_OFF = 82.8                 # inizio del vano elettronica
# ---------------- D ----------------
D_ALT, D_S = 48.0, 34.0
DB_X, DB_Y, DB_ALT, DB_S = 129.4, 84.6, 54.6, 41.0       # scatola batteria: vano, altezza, separazione
# ---------------- C ----------------
C_RF, C_RI = 31.0, 124.2     # raggio del foro centrale passante, raggio interno del guscio
C_ALT, C_S = 58.0, 38.0
C_BAT = (-50.5, 36.6)
POS_C = {"modulo rele'": (-37.5, -92, 0), "basetta ingressi": (-34, -118, 0), "ESP32-S3": (-66, -32, 90), "modem": (-100.5, -40, 90), "XL6009": (-106.8, 37.9, 0),
         "LM2596": (-82.5, -65.5, 0), "basetta pilotaggi": (-70, -88, 0), "MPU6050": (42.5, -96, 0)}
C_CONN = (40.5, -75.0)
C_POM = tuple((round((C_RI-9.4)*math.cos(math.radians(a)), 1), round((C_RI-9.4)*math.sin(math.radians(a)), 1)) for a in (45, 140, 212, -48))
C_VITI = ((-59.5, 48-14.0), (-104, -52+4.0), (96, 6.0), (92, -62.0))
C_APP = ((-52, -36.5), (0, -96.5), (0, -60), (52, -60), (52, 15), (-85, 30), (-68, 0), (-40, -96), (38, -98))

def rett(x0, x1, y0, y1, z0, z1, r): return cq.Workplane("XY", origin=((x0+x1)/2, (y0+y1)/2, z0)).rect(x1-x0, y1-y0).extrude(z1-z0).edges("|Z").fillet(r)
def tutti(w, agg, sag):
    for a in agg: w = w.union(a.intersect(sag))
    return w
def togli(w, tg):
    for t in tg: w = w.cut(t)
    return w
def xz(pts, y0, y1): return cq.Workplane("XZ", origin=(0, y1, 0)).polyline(pts).close().extrude(y1-y0)

def guscio(X, Y, zb, S, alt):
    """Base e coperchio di una scatola con vano X x Y (origine esterna 0, 0). zb = quota del fondo esterno."""
    xe, ye = X+2*PAR, Y+2*PAR
    f = rett(0, xe, 0, ye, zb, alt, R_ANG).faces(">Z").edges().fillet(R_TETTO).faces("<Z").edges().chamfer(1.2)
    i = rett(PAR, xe-PAR, PAR, ye-PAR, zb+FONDO, alt-TETTO, R_ANG-PAR).faces(">Z").edges().fillet(R_TETTO-TETTO+.6)
    g = f.cut(i); t = box(-50, 400, -50, 300, 0, S)
    return g.intersect(t), g.cut(t), i

def alette(ye, xs, zb):
    """Asole per cinghie, fascette o velcro fino a 25 mm, sui due lati lunghi."""
    o = []
    for x in xs:
        for y0, y1, a, b in ((-12, 2, -8.2, -3.4), (ye-2, ye+12, ye+3.4, ye+8.2)):
            w = box(x-17, x+17, y0, y1, zb, zb+4.4); w = w.edges("|Z and "+("<Y" if y0 < 0 else ">Y")).fillet(6); o.append(w.cut(tondo(box(x-13, x+13, a, b, zb-1, zb+6), 1.5)))
    return o
def costole(cx, zb):
    """Due costole esterne sul lato y = 0 con l'inserto M3: li' si avvita la vaschetta optional."""
    a = [box(cx+s*VASC_FORI/2-5.5, cx+s*VASC_FORI/2+5.5, -4.4, 1, zb, zb+VASC_Z+7).edges("|Z and <Y").fillet(2).edges(">Z").chamfer(.8) for s in (-1, 1)]
    t = [cq.Workplane("XZ", origin=(cx+s*VASC_FORI/2, -4.5, zb+VASC_Z)).circle(F_M3/2).extrude(-6.6) for s in (-1, 1)]
    return a, t+[cq.Workplane("XZ", origin=(cx, -1, zb+VASC_Z)).circle(FORO_CAVO/2).extrude(-PAR-3)]
def foro_cavo(cx, zb): return cq.Workplane("XZ", origin=(cx, 0, zb+VASC_Z))
def tappino_lato(cx, zb): return foro_cavo(cx, zb).circle(FORO_CAVO/2-.1).extrude(-PAR-.6).union(foro_cavo(cx, zb).circle(4.8).extrude(1.6))

def lingue(ys, S, X0=0):
    """Linguette del coperchio sul lato x = 0 (raccordate, base larga) e finestre nella base."""
    l = [xz([(PAR-1, S+8), (PAR+2.6, S+4), (PAR+2.6, S-8.6), (PAR+GIOCO, S-8.1), (.7, S-7), (.7, S-6), (PAR+GIOCO, S-4), (PAR+GIOCO, S), (PAR-1, S)], y-13, y+13) for y in ys]
    f = [xz([(-1, S-9), (PAR+1, S-10), (PAR+1, S-3), (0, S-4.8), (-1, S-4.8)], y-13.6, y+13.6) for y in ys]
    return l, f
def bordino(x0, x1, ye, S):
    """Bordo del coperchio che entra nella base lungo i due lati lunghi."""
    o = []
    for v in (0, 1):
        p = [(PAR-1, S+5), (PAR+GIOCO, S+5), (PAR+2, S+3), (PAR+2, S-3), (PAR+GIOCO, S-3), (PAR+GIOCO, S), (PAR-1, S)]
        if v: p = [(ye-a, b) for a, b in p]
        o.append(cq.Workplane("YZ", origin=(x0, 0, 0)).polyline(p).close().extrude(x1-x0))
    return o
def pomo_base(x, y, zb, S, piede):
    t = [cil(x, y, S-12, S+1, F_M4), cil(x, y, S-2.5, S+1, 8.6)]
    if piede: t.append(cil(x, y, zb-1, zb+6, 6.1))
    return cil(x, y, zb, S, 13), t
def pomo_cop(x, y, S, alt): return cil(x, y, S, alt, POM_POZZO+4), [cil(x, y, S+POM_FONDO, alt+5, POM_POZZO), cil(x, y, S-1, alt, 4.6)]

def elettronica_base(ox, oy, zb, S):
    """Sostegni, inserti e pomelli del vano elettronica con angolo interno in ox, oy."""
    z0 = zb+FONDO; a, t = [], []
    for x, y in E_VITI: a.append(cil(ox+x, oy+y, zb+.5, z0+SOTTO, 9)); t.append(cil(ox+x, oy+y, z0+SOTTO-6.4, z0+SOTTO+1, F_M3))
    for x, y in E_APP+E_COL: a.append(cil(ox+x, oy+y, zb+.5, z0+SOTTO, 8))
    return a, t

def slitta_e():
    """Piastra elettronica di B e D, uguale per le due varianti (z = 0 faccia inferiore)."""
    s = rett(.8, VX-.8, .8, VY-.8, 0, SL_S, R_ANG-PAR-.8)
    for x, y in E_POM: s = s.cut(cil(x, y, -1, 5, 15)).cut(box(x-7.5 if x < 50 else x, x if x < 50 else x+20, *((y-20, y+7.5) if y < 50 else (y-7.5, y+20)), -1, 5)).cut(box(x-7.5, x+20, *((y-20, y) if y < 50 else (y, y+20)), -1, 5))
    s = s.cut(box(-1, 3.6, 10.5, 40.5, -1, 5)).cut(box(-1, 3.6, VY-40.5, VY-10.5, -1, 5))      # spazio per le linguette
    a, t = K.sedi(POS_E, SL_S)
    cx, cy = E_CONN; a += [cil(cx+3.8, cy+d, SL_S-.2, SL_S+3, 7) for d in (3.5, K.CONN_LY/2, K.CONN_LY-3.5)]+[tondo(box(cx+16, cx+20, cy+2, cy+K.CONN_LY-2, SL_S-.2, SL_S+3), 1)]
    t += [cil(cx+3.8, cy+d, -1, 6, 2.5) for d in (3.5, K.CONN_LY-3.5)]
    for w in a: s = s.union(w)
    for x, y in E_VITI: t.append(cil(x, y, -1, 5, 3.4))
    for y in (47, 57, 67, 77): t += [box(186, 187.8, y-1.9, y+1.9, -1, 5), box(191.4, 193.2, y-1.9, y+1.9, -1, 5)]    # pettine: qui si legano i cavi in uscita
    t += [box(1.5, 3.2, y, y+3.8, -1, 5) for y in (60, 70)]+[box(-1, .81, 0, 1, -1, 0)]
    return togli(s, t)
def moduli_e(ox, oy, z):
    """Componenti sulla piastra E con faccia inferiore a quota z."""
    r = {n: [(w.translate((ox, oy, 0)), c) for w, c in l] for n, l in K.montati(POS_E, z+SL_S).items()}
    r["basetta connettori"], r["spine"] = K.connettori(ox+E_CONN[0], oy+E_CONN[1], z+SL_S+3); return r
def viti_e(ox, oy, z, pos=None, viti=None, conn=None):
    pos, viti, conn = pos or POS_E, viti or E_VITI, conn or E_CONN; zp = z+SL_S; M = K.M_VITE; v = K.vite
    x, y, r = pos["modulo rele'"]; mx, my, _ = pos["MPU6050"]
    d = {"viti piastra": [(v(ox+a, oy+b, zp, 8, 3, 5.5, 2.5), M) for a, b in viti], "viti rele'": [(w.translate((ox, oy, 0)), c) for w, c in K.viti_rele(x, y, r, zp)],
         "viti sensore e connettori": [(v(ox+mx+K.MPU[0]/2+s*K.MPU_FORI/2, oy+my+2.8, zp+SL_ALZ+1.6, 6, 2.5, 5, 2), M) for s in (-1, 1)]+[(v(ox+conn[0]+3.8, oy+conn[1]+e, zp+4.6, 6, 2.5, 5, 2), M) for e in (3.5, K.CONN_LY-3.5)]}
    d["inserti"] = [(cil(ox+a, oy+b, z-6, z, 4.6).cut(cil(ox+a, oy+b, 0, 60, 3)), "#d9b44a") for a, b in viti]; return d
def viti_pomelli(l, S): return [(cq.Workplane("XY", origin=(x, y, S+POM_FONDO+4.6)).polygon(6, 8).extrude(2.8).union(cil(x, y, S+POM_FONDO+4.6-16, S+POM_FONDO+4.6, 4)), K.M_VITE) for x, y in l]

def bocca(xe, oy, S, z1):
    """Uscita cavi: gola nella base, linguetta nel coperchio."""
    y0, y1, h = E_USCITA; return box(xe-PAR-3, xe+1, oy+y0, oy+y1, S-h-3, S+1), box(xe-PAR, xe, oy+y0+.5, oy+y1-.5, S-3, S+1).edges("|X and <Z").fillet(1.5)

def nervature(xs, ys, x0, x1, y0, y1, zi, h): return [box(x-1.2, x+1.2, y0, y1, zi-h, zi+1) for x in xs]+[box(x0, x1, y-1.2, y+1.2, zi-h, zi+1) for y in ys]
def sfiati(ys, S): return [box(-1, PAR+4, y-1.1, y+1.1, S+7.5, S+13.5).edges("|X").fillet(1) for y in ys]

def batteria(x, y, z, r):
    """Batteria coricata; r = 0 terminali a sinistra (come nella A), 90 = verso y basso, 180 = destra, 270 = y alto."""
    w = [(tondo(box(0, BATT[0], 0, BATT[1], 0, BATT[2]), 1.5, "|X"), "#3b4048"), (box(-BATT_FAST, 0, 14, 20, 20, 21), "#c0392b"), (box(-BATT_FAST, 0, 50, 56, 20, 21), "#9aa0a6")]
    dx, dy = {0: (0, 0), 90: (BATT[1], 0), 180: (BATT[0], BATT[1]), 270: (0, BATT[0])}[r]
    return [(a.rotate((0, 0, 0), (0, 0, 1), r).translate((x+dx, y+dy, z)), c) for a, c in w]

# ================= B "sottopiano" =================
def b_pezzi():
    X, Y = B_OFF+VX, VY; xe, ye = X+2*PAR, Y+2*PAR; ox = PAR+B_OFF; oy = PAR; zb, S = PIEDI, B_S; z0 = zb+FONDO
    b, c, inn = guscio(X, Y, zb, S, B_ALT); sag = rett(0, xe, 0, ye, zb, S, R_ANG)
    a, t = elettronica_base(ox, oy, zb, S)
    a.append(box(ox-3, ox-.2, 0, ye, z0-.5, S)); t.append(box(ox-4, ox+1, ye-17, ye-6, S-14, S+1))       # parete batteria / elettronica e passaggio dei suoi fili
    bx, by = PAR+B_BAT[0], PAR+B_BAT[1]
    a += [box(bx+10, bx+24, by-3.6, by-.6, z0-.5, z0+24), box(bx+46, bx+60, by-3.6, by-.6, z0-.5, z0+24), box(bx+27, bx+43, by+BATT[0]+.6, by+BATT[0]+3.6, z0-.5, z0+24),
          box(bx-3.4, bx-.6, by+38, by+62, z0-.5, z0+24)]
    piedi = [(ox+x, oy+y) for x, y in E_POM]+[(PAR+8, PAR+6.6), (PAR+8, ye-PAR-6.6), (ox-9, PAR+6.6), (ox-9, ye-PAR-6.6)]
    for x, y in piedi[2:]: a.append(cil(x, y, zb+.5, zb+7.4, 11)); t.append(cil(x, y, zb-1, zb+6, 6.1))
    for x, y in piedi[:2]: p, q = pomo_base(x, y, zb, S, True); a.append(p); t += q
    li, fi = lingue((PAR+25.5, ye-PAR-25.5), S); g, l = bocca(xe, oy, S, 0); t += fi+[g]
    co, tc = costole(xe/2, zb); b = tutti(b, a, sag)
    for w in co+alette(ye, (40, xe-40), zb): b = b.union(w.cut(rett(PAR, xe-PAR, PAR, ye-PAR, 0, 90, R_ANG-PAR)))
    b = togli(b, t+tc)
    zi = B_ALT-TETTO; ps = z0+SOTTO+SL_S
    ac = nervature([ox+x for x in (22, 48, 75, 103, 130.6, 156)], [oy+y for y in (18, 44, 66, 88, 114)], ox-.2, xe-1, 1, ye-1, zi, 5)+[box(ox-3, ox-.2, 0, ye, S+.4, zi+1)]
    ac += [cil(ox+x, oy+y, ps+.3, zi+1, 7) for x, y in E_COL]; tc = [box(ox-4, ox+1, ye-17, ye-6, S-1, S+5)]
    for x, y in piedi[:2]: p, q = pomo_cop(x, y, S, B_ALT); ac.append(p); tc += q
    for w in ac: c = c.union(w.intersect(inn))
    for w in li+bordino(16, ox-8, ye, S)+bordino(ox+8, xe-34, ye, S)+[l]: c = c.union(w)
    c = togli(c, tc+sfiati(range(32, 107, 9), S))
    # staffa: barra con foro parametrico, due viti M4 nell'asola di un'aletta
    sx = xe-40; st = tondo(box(sx-60, sx+17, ye+1, ye+31, zb+4.6, zb+9.6), 7).cut(cil(sx-46, ye+16, 0, 30, FORO_RUOTA))
    for d in (-9, 9): st = st.cut(cil(sx+d, ye+5.8, 0, 30, 4.4))
    st = st.cut(box(sx-13, sx+13, ye+13, ye+19, 0, 30).edges("|Z").fillet(2.5))
    return {"base": b, "coperchio": c, "piastra_elettronica": slitta_e().translate((ox, oy, z0+SOTTO)), "tappino": tappino_lato(xe/2, zb), "staffa": st, "piedino": piedino(*piedi[2])}
def piedino(x, y): return cil(x, y, 0, PIEDI, 17).edges("<Z").chamfer(1).union(cil(x, y, PIEDI-.1, PIEDI+5.4, 5.9))

# ================= D "in due pezzi" =================
def d_pezzi():
    X, Y = VX, VY; xe, ye = X+2*PAR, Y+2*PAR; ox = oy = PAR; S = D_S; z0 = FONDO
    b, c, inn = guscio(X, Y, 0, S, D_ALT); sag = rett(0, xe, 0, ye, 0, S, R_ANG); a, t = elettronica_base(ox, oy, 0, S)
    pom = [(ox+x, oy+y) for x, y in E_POM]
    for x, y in pom: p, q = pomo_base(x, y, 0, S, False); a.append(p); t += q
    li, fi = lingue((PAR+25.5, ye-PAR-25.5), S); g, l = bocca(xe, oy, S, 0); t += fi+[g, cq.Workplane("YZ", origin=(-1, oy+67, 20)).circle(3.7).extrude(PAR+3)]   # cavo dalla scatola batteria
    co, tc = costole(xe/2, 0); b = tutti(b, a, sag)
    for w in co+alette(ye, (30, xe-30), 0): b = b.union(w.cut(rett(PAR, xe-PAR, PAR, ye-PAR, -1, 90, R_ANG-PAR)))
    b = togli(b, t+tc); zi = D_ALT-TETTO
    ac = nervature([ox+x for x in (30, 75, 130.6)], [oy+y for y in (18, 66, 114)], 1, xe-1, 1, ye-1, zi, 3); tc = []
    for x, y in pom: p, q = pomo_cop(x, y, S, D_ALT); ac.append(p); tc += q
    for w in ac: c = c.union(w.intersect(inn))
    for w in li+bordino(16, xe-34, ye, S)+[l]: c = c.union(w)
    c = togli(c, tc)
    r = {"base": b, "coperchio": c, "piastra_elettronica": slitta_e().translate((ox, oy, z0+SOTTO)), "tappino": tappino_lato(xe/2, 0)}
    # scatola batteria: disegnata accanto, a x negativo
    X, Y, S, alt = DB_X, DB_Y, DB_S, DB_ALT; xe, ye = X+2*PAR, Y+2*PAR
    b, c, inn = guscio(X, Y, 0, S, alt); sag = rett(0, xe, 0, ye, 0, S, R_ANG); bx, by = PAR+7, PAR+3
    pom = [(xe-12, PAR+38)]; a = [box(bx+BATT[0]+.6, bx+BATT[0]+3.6, by+24, by+30, z0-.5, z0+22), box(bx+BATT[0]+.6, bx+BATT[0]+3.6, by+60, by+68, z0-.5, z0+22)]
    a += [box(bx+x, bx+x+16, by+BATT[1]+.6, by+BATT[1]+3, z0-.5, z0+16) for x in (12, 70)]+[box(bx-3.6, bx-.6, by+28, by+42, z0-.5, z0+24)]; t = []
    for x, y in pom: p, q = pomo_base(x, y, 0, S, False); a.append(p); t += q
    li, fi = lingue((ye/2-17.4, ye/2+17.4), S); b = tutti(b, a, sag)
    for w in alette(ye, (xe/2,), 0): b = b.union(w.cut(rett(PAR, xe-PAR, PAR, ye-PAR, -1, 90, R_ANG-PAR)))
    b = togli(b, t+fi+[cq.Workplane("YZ", origin=(xe-PAR-3, ye-PAR-14, 20)).circle(3.7).extrude(PAR+5)])
    ac = []; tc = sfiati((ye/2-34, ye/2, ye/2+34), S-3.5)
    for x, y in pom: p, q = pomo_cop(x, y, S, alt); ac.append(p); tc += q
    for w in ac: c = c.union(w.intersect(inn))
    for w in li+bordino(16, xe-26, ye, S): c = c.union(w)
    r.update({"base_batteria": b.translate(D_BAT0), "coperchio_batteria": togli(c, tc).translate(D_BAT0)}); return r
D_BAT0 = (-(DB_X+2*PAR)-40, 20, 0)

# ================= C "tonda" =================
def anello(r0, r1, z0, z1): return cq.Workplane("XY", origin=(0, 0, z0)).circle(r1).circle(r0).extrude(z1-z0)
def c_pezzi():
    zb, S = PIEDI, C_S; z0 = zb+FONDO; re, ri = C_RI+PAR, C_RF+PAR
    f = anello(C_RF, re, zb, C_ALT).faces(">Z").edges().fillet(R_TETTO-1).faces("<Z").edges().chamfer(1.2); i = anello(ri, C_RI, z0, C_ALT-TETTO)
    t = box(-300, 300, -300, 300, 0, S); g = f.cut(i); b, c = g.intersect(t), g.cut(t); sag = anello(C_RF+.1, re-.1, zb, S)
    a, tg = [], []; bx, by = C_BAT; zs = z0+SOTTO
    for x, y in C_VITI: a.append(cil(x, y, zb+.5, zs, 9)); tg.append(cil(x, y, zs-6.4, zs+1, F_M3))
    for x, y in C_APP: a.append(cil(x, y, zb+.5, zs, 8))
    a += [box(bx-3.6, bx-.6, by+4, by+64, z0-.5, S-6), box(bx+BATT[0]+.6, bx+BATT[0]+3.6, by+27, by+43, z0-.5, z0+24)]
    a += [box(x-1.4, x+1.4, by+BATT[1]+.6, 130, z0-.5, z0+24) for x in (-30, 0, 30)]
    for x, y in C_POM: p, q = pomo_base(x, y, zb, S, True); a.append(p); tg += q
    b = tutti(b, a, sag)
    for d in (30, 150, 270+20):                                                                             # alette con asola, dentro i 290 mm
        w = box(re-3, re+9, -17, 17, zb, zb+4.4).edges("|Z and >X").fillet(5).cut(tondo(box(re+1.2, re+5.4, -13, 13, zb-1, zb+6), 1.4)).cut(cq.Workplane("XY").circle(C_RI+1).extrude(30)); b = b.union(w.rotate((0, 0, 0), (0, 0, 1), d))
    b = togli(b, tg+[box(C_RI-13, re+3, C_USC[0], C_USC[1], S-15, S+1), cq.Workplane("XZ", origin=(0, -C_RI+4, 32)).circle(FORO_CAVO/2).extrude(12)])
    zi = C_ALT-TETTO; ac = []; tc = []
    for d in range(195, 375, 20): ac.append(box(ri-1, C_RI+1, -1.2, 1.2, zi-4, zi+1).rotate((0, 0, 0), (0, 0, 1), d))
    ac.append(anello(76, 78.4, zi-4, zi+1).cut(box(-60, 62, 0, 150, 0, 90)))
    for x, y in C_POM: p, q = pomo_cop(x, y, S, C_ALT); ac.append(p); tc += q
    for s in (-1, 1): ac.append(cil(s*VASC_FORI/2, C_VASC, C_ALT-7.4, C_ALT-1, 9.5)); tc.append(cil(s*VASC_FORI/2, C_VASC, C_ALT-6.4, C_ALT+1, F_M3))
    for w in ac: c = c.union(w.intersect(i))
    bo = anello(ri-1, ri+2, S-3, S+4).cut(anello(ri-2, ri+GIOCO, S-4, S)).union(anello(C_RI-2, C_RI+1, S-3, S+4).cut(anello(C_RI-GIOCO, C_RI+2, S-4, S)))
    bo = bo.cut(box(C_RI-14, re+3, C_USC[0]-2, C_USC[1]+2, 0, S)).cut(box(-54, 58, 30, 112, 0, 90))
    c = c.union(bo).union(anello(C_RI, re, S-3, S+1).intersect(box(C_RI-14, re, C_USC[0]+.5, C_USC[1]-.5, 0, 90)))
    for x, y in C_POM: tc.append(cil(x, y, S-4, S-.01, 14))
    for d in (76, 82, 88, 94, 100): tc.append(box(C_RI-4, re+2, -1.1, 1.1, S+6, S+12).rotate((0, 0, 0), (0, 0, 1), d))
    c = togli(c, tc)
    p = anello(ri+3, C_RI-2.8, 0, SL_S).cut(box(0, 140, 34.5, 140, -1, 5)).cut(box(-140, 0, 66, 140, -1, 5)).cut(box(-55.2, 60, 33, 140, -1, 5))
    a, t = K.sedi(POS_C, SL_S); cx, cy = C_CONN
    a += [cil(cx+3.8, cy+d, SL_S-.2, SL_S+3, 7) for d in (3.5, K.CONN_LY/2, K.CONN_LY-3.5)]+[tondo(box(cx+16, cx+20, cy+2, cy+K.CONN_LY-2, SL_S-.2, SL_S+3), 1)]
    t += [cil(cx+3.8, cy+d, -1, 6, 2.5) for d in (3.5, K.CONN_LY-3.5)]+[cil(x, y, -1, 5, 3.4) for x, y in C_VITI]+[cil(x, y, -1, 5, 15.4) for x, y in C_POM]
    for y in (-40, -30, -20, -10): t += [box(105, 106.8, y-1.9, y+1.9, -1, 5), box(110.4, 112.2, y-1.9, y+1.9, -1, 5)]
    lim = anello(ri+1, C_RI-2.6, -1, 30)
    for w in a: p = p.union(w.intersect(lim))
    p = togli(p, t)
    st = cq.Workplane("XY", origin=(0, 0, C_ALT)).circle(49).extrude(6).edges(">Z").chamfer(1.5).union(cil(0, 0, C_ALT-8, C_ALT+1, 2*C_RF-1)).cut(cil(0, 0, C_ALT-9, C_ALT-3, 2*C_RF-9)).cut(cil(0, 0, 0, 90, FORO_RUOTA))
    tp = cq.Workplane("XZ", origin=(0, -re, 32)).circle(4.8).extrude(1.8).union(cq.Workplane("XZ", origin=(0, -re+PAR+.6, 32)).circle(FORO_CAVO/2-.1).extrude(PAR+.6))
    return {"base": b, "coperchio": c, "piastra_elettronica": p.translate((0, 0, zs)), "tappino": tp, "staffa": st, "piedino": piedino(*C_POM[0])}
C_USC = (-46.0, -4.0); C_VASC = -84.0

# ================= vaschetta optional del ricevitore, unica per B, C, D =================
VA_X, VA_Y, VA_F = K.RIC[0]+1.2, K.RIC[1]+1.2, 3.0
def vaschetta():
    """Origine: centro X, faccia di appoggio alla scatola in y = 0, vaschetta verso y negativo, fondo in z = 0. Si avvita di fianco (B, D) o sopra (C)."""
    p = VA_F; w = tondo(box(-VA_X/2-2.4, VA_X/2+2.4, -VA_Y-p-2.4, 0, 0, 14), 5).cut(tondo(box(-VA_X/2, VA_X/2, -VA_Y-p, -p, p, 40), 3))
    w = w.union(box(-VA_X/2+2, VA_X/2-2, -p, 0, 0, VASC_Z+8).edges("|Y and >Z").fillet(6)).cut(box(-VA_X/2+14, VA_X/2-14, -VA_Y-10, -VA_Y, 8, 30).edges("|Y and <Z").fillet(3))
    for s in (-1, 1):
        x = s*VASC_FORI/2; w = w.cut(cq.Workplane("XZ", origin=(x, 1, VASC_Z)).circle(1.7).extrude(9)).cut(cq.Workplane("XZ", origin=(x, -p-.01+0, VASC_Z)).circle(3.2).workplane(offset=-1.9).circle(1.7).loft())
        w = w.cut(cil(x, VA_FY, -1, 9, 3.4)).cut(cq.Workplane("XY", origin=(x, VA_FY, p+.01)).circle(3.2).workplane(offset=-1.9).circle(1.7).loft())
        w = w.cut(box(s*38-10.5, s*38+10.5, -VA_Y-p+2, -VA_Y-p+5, -1, 5)).cut(box(s*38-10.5, s*38+10.5, -p-6, -p-3, -1, 5))              # asole velcro da 20 mm
    return w.cut(cil(0, -10, -1, 9, 9)).cut(tondo(box(-22, 22, -VA_Y+8, -44, -1, 9), 4)).cut(cq.Workplane("XZ", origin=(0, 1, VASC_Z)).circle(4).extrude(9))
VA_FY = -32.0
def opt_pezzi(): return {"vaschetta_ricevitore": vaschetta()}
def ric_opt(): return tondo(box(-K.RIC[0]/2, K.RIC[0]/2, -VA_F-.6-K.RIC[1], -VA_F-.6, VA_F, VA_F+K.RIC[2]), 3)
def monta_opt(v, w):
    """Porta vaschetta o ricevitore nella posizione di montaggio della variante."""
    if v == "c": return w.translate((0, C_VASC-VA_FY, C_ALT))
    return w.translate((((B_OFF+VX if v == "b" else VX)+2*PAR)/2, -4.4, PIEDI if v == "b" else 0))

# ================= interfaccia usata da verifiche, esportazione e render =================
def pezzi(v): return {"b": b_pezzi, "c": c_pezzi, "d": d_pezzi, "opt": opt_pezzi}[v]()
def pom_xy(v):
    if v == "b": return [(PAR+B_OFF+x, PAR+y, B_S) for x, y in E_POM]
    if v == "c": return [(x, y, C_S) for x, y in C_POM]
    if v == "d": return [(PAR+x, PAR+y, D_S) for x, y in E_POM]+[(DB_X+2*PAR-12+D_BAT0[0], PAR+38+D_BAT0[1], DB_S)]
    return []
def pomelli(v): return [(x, y, S+POM_FONDO) for x, y, S in pom_xy(v)]
def piedi(v):
    if v == "c": return list(C_POM)
    if v != "b": return []
    ox, ye = PAR+B_OFF, VY+2*PAR; return [(ox+x, PAR+y) for x, y in E_POM]+[(PAR+8, PAR+6.6), (PAR+8, ye-PAR-6.6), (ox-9, PAR+6.6), (ox-9, ye-PAR-6.6)]
def componenti(v):
    if v == "b": r = moduli_e(PAR+B_OFF, PAR, PIEDI+FONDO+SOTTO); r["batteria"] = batteria(PAR+B_BAT[0], PAR+B_BAT[1], PIEDI+FONDO, 270); return r
    if v == "d": r = moduli_e(PAR, PAR, FONDO+SOTTO); r["batteria"] = [(w.translate(D_BAT0), c) for w, c in batteria(PAR+7, PAR+3, FONDO, 180)]; return r
    z = PIEDI+FONDO+SOTTO; r = K.montati(POS_C, z+SL_S); r["basetta connettori"], r["spine"] = K.connettori(*C_CONN, z+SL_S+3); r["batteria"] = batteria(*C_BAT, PIEDI+FONDO, 180); return r
def viteria(v):
    if v == "b": r = viti_e(PAR+B_OFF, PAR, PIEDI+FONDO+SOTTO)
    elif v == "d": r = viti_e(PAR, PAR, FONDO+SOTTO)
    else: r = viti_e(0, 0, PIEDI+FONDO+SOTTO, POS_C, C_VITI, C_CONN)
    r["viti pomelli"] = [w for x, y, S in pom_xy(v) for w in viti_pomelli([(x, y)], S)]
    r["inserti"] += [(cil(x, y, S-8.7, S-2.7, 6).cut(cil(x, y, 0, 60, 4)), "#d9b44a") for x, y, S in pom_xy(v)]
    r["anelli"] = [(cil(x, y, S-1.7, S-.2, 6.6).cut(cil(x, y, 0, 60, 4)), "#15181c") for x, y, S in pom_xy(v)]; return r