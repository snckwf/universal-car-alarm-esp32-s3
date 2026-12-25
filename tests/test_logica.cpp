// Prova su PC della logica del firmware. Usa gli stessi .h dello sketch, senza Arduino.
// g++ -std=c++17 -Wall -Wextra -fsanitize=address,undefined -I <cartella sketch> test_logica.cpp -o test && ./test
#include "centrale.h"
#include "modem.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
static int ok = 0, ko = 0;
#define V(x) do { if (x) ok++; else { ko++; printf("  ERRORE riga %d: %s\n", __LINE__, #x); } } while (0)

struct Banco {
  Config c; Ingressi in; ms_t t; Centrale k; std::vector<Evento> ev;
  ms_t sirena = 0, blocco = 0; int fronti = 0, impulsi = 0, bloccoPericoloso = 0; bool pf = false, ps = false;
  explicit Banco(std::function<void(Config &)> f = nullptr, ms_t inizio = 1000) : t(inizio), k(c) { c.diSerie(); c[K_RADIO] = 1; if (f) f(c); k.avvia(Salvato(), in, t, true); }
  void gira(ms_t ms, ms_t passo = 20) {
    for (ms_t fine = t + ms; t < fine;) {
      t += passo; k.aggiorna(in, t);
      auto &u = k.uscite();
      if (u.sirena) { sirena += passo; if (!ps) fronti++; } ps = u.sirena;
      if (u.frecce && !pf) impulsi++; pf = u.frecce;
      if (u.blocco) { blocco += passo; if (in.quadro && k.stato() == DISINSERITO) bloccoPericoloso++; }
      Evento e; while (k.prossimo(e)) ev.push_back(e);
    }
  }
  void azzera() { sirena = blocco = 0; fronti = impulsi = 0; ev.clear(); }
  int conta(TipoEvento e, int causa = -1) { int n = 0; for (auto &x : ev) n += x.tipo == e && (causa < 0 || x.causa == causa); return n; }
  void radio() { in.telecomando = true; gira(300); in.telecomando = false; gira(300); }
  void inserito() { gira(4000); radio(); gira(16000); V(k.stato() == INSERITO); azzera(); }
};

static void zone() {
  puts("zone, tempi, squilli");
  Banco b; b.gira(4000);
  b.radio(); V(b.k.stato() == USCITA); V(b.fronti == 1); V(b.k.restano() <= 15 && b.k.restano() >= 14);
  b.gira(15000); V(b.k.stato() == INSERITO);
  b.in.aMassa[0] = true; b.gira(40); b.in.aMassa[0] = false; b.gira(500); V(b.k.stato() == INSERITO);  // disturbo
  b.in.aMassa[0] = true; b.gira(200); V(b.k.stato() == ALLARME); V(b.conta(E_ALLARME, 0) == 1); V(b.k.zonaInAllarme(0));
  b.azzera(); b.radio(); V(b.k.stato() == DISINSERITO); b.gira(3000); V(b.fronti == 4);  // memoria: 4 squilli
  Banco d; d.inserito(); d.radio(); d.gira(3000); V(d.fronti == 2);
  // porta aperta: esclusa, squillo lungo, riammessa quando si chiude da 3 s
  Banco e; e.in.aMassa[1] = true; e.gira(4000); e.radio(); e.azzera(); e.gira(16500); V(e.conta(E_ZONA_ESCLUSA, 1) == 1); V(e.sirena >= 900 && e.sirena <= 1100);
  V(!e.k.zonaSorvegliata(1)); e.gira(60000); V(e.k.stato() == INSERITO);
  e.in.aMassa[1] = false; e.gira(2500); V(!e.k.zonaSorvegliata(1)); e.gira(1000); V(e.k.zonaSorvegliata(1)); V(e.conta(E_ZONA_RIAMMESSA, 1) == 1);
  e.in.aMassa[1] = true; e.gira(200); V(e.k.stato() == ALLARME);
  // plafoniera temporizzata: la linea resta bassa ancora per 2 s dopo la fine dell'uscita
  Banco f; f.gira(4000); f.radio(); f.in.aMassa[0] = true; f.gira(16500); f.in.aMassa[0] = false; f.gira(20000); V(f.k.stato() == INSERITO && f.conta(E_ALLARME) == 0 && f.k.zonaSorvegliata(0));
  // 3 porte: le posteriori non contano; zona esclusa; contatto NC
  Banco g([](Config &c) { c[K_PORTE] = 3; c[K_ZATT + 5] = 0; }); g.inserito(); g.in.aMassa[2] = g.in.aMassa[5] = true; g.gira(5000); V(g.k.stato() == INSERITO);
  Banco h([](Config &c) { c[K_ZNC + 4] = 1; }); h.in.aMassa[4] = true; h.inserito(); h.in.aMassa[4] = false; h.gira(200); V(h.k.stato() == ALLARME);
  // zona ritardata
  Banco i([](Config &c) { c[K_ZRIT] = 1; }); i.inserito(); i.in.aMassa[0] = true; i.gira(200); V(i.k.stato() == INGRESSO); i.gira(10000); V(i.k.stato() == INGRESSO); i.radio(); V(i.k.stato() == DISINSERITO && i.conta(E_ALLARME) == 0);
  Banco l([](Config &c) { c[K_ZRIT] = 1; }); l.inserito(); l.in.aMassa[0] = true; l.gira(15300); V(l.k.stato() == ALLARME);
  Banco m([](Config &c) { c[K_ZRIT] = 1; }); m.inserito(); m.in.aMassa[0] = true; m.gira(1000); m.in.aMassa[1] = true; m.gira(200); V(m.k.stato() == ALLARME);
  // ritardata, 3 allarmi: poi non deve restare bloccata in INGRESSO
  Banco n([](Config &c) { c[K_ZRIT] = 1; c[K_SIRENA] = 20; }); n.inserito();
  for (int j = 0; j < 5; j++) { n.in.aMassa[0] = true; n.gira(40000); n.in.aMassa[0] = false; n.gira(5000); } V(n.conta(E_ALLARME, 0) == 3); V(n.k.stato() == INSERITO);
}

static void sirena() {
  puts("sirena: durata, limite, tre allarmi per zona");
  Banco b([](Config &c) { c[K_SIRENA] = 170; }); b.inserito(); b.in.aMassa[0] = true; b.gira(300000); V(b.sirena > 120000 && b.sirena < 170000); V(b.k.stato() == INSERITO);
  // allarmi a catena di tutte le zone: nello stesso evento mai oltre 180 s dal primo all'ultimo suono
  Banco d([](Config &c) { c[K_SIRENA] = 170; }); d.inserito(); ms_t ultimo = 0, gruppo = 0, massimo = 0;
  for (int j = 0; j < 20; j++) { d.in.aMassa[j % 6] = !d.in.aMassa[j % 6]; for (int q = 0; q < 1000; q++) { d.gira(20); if (d.k.uscite().sirena) { gruppo = !ultimo || d.t - ultimo > 60000 ? 0 : gruppo + (d.t - ultimo); ultimo = d.t; massimo = std::max(massimo, gruppo); } } } V(massimo > 100000 && massimo < 180000); printf("  suono di un evento, pause comprese: %llu ms\n", (unsigned long long)massimo);
  // max 3 per zona
  Banco e([](Config &c) { c[K_SIRENA] = 20; }); e.inserito();
  for (int j = 0; j < 6; j++) { e.in.aMassa[0] = true; e.gira(1000); e.in.aMassa[0] = false; e.gira(90000); } V(e.conta(E_ALLARME, 0) == 3);
  // SIRENA OFF
  Banco f; f.inserito(); f.in.aMassa[0] = true; f.gira(1000); V(f.k.fermaSirena(F_SMS) == FATTO); f.azzera(); f.gira(100000); V(f.sirena == 0); V(f.k.stato() == ALLARME);
  // senza squilli e di notte
  Banco g([](Config &c) { c[K_SQUILLI] = 0; }); g.gira(4000); g.radio(); V(g.sirena == 0); g.gira(16000); g.in.aMassa[0] = true; g.gira(2000); V(g.sirena > 0);
  Banco h([](Config &c) { c[K_NOTTE] = 1; }); h.in.minuti = 1400; h.gira(4000); h.radio(); V(h.sirena == 0);
  Banco i([](Config &c) { c[K_NOTTE] = 1; }); i.in.minuti = -1; i.gira(4000); i.radio(); V(i.fronti == 1);
  Banco l([](Config &c) { c[K_NOTTE] = 1; }); l.in.minuti = 420; V(!l.k.notte()); l.gira(100); V(!l.k.notte()); l.in.minuti = 419; l.gira(100); V(l.k.notte());
}

static void blocco() {
  puts("blocco motore");
  for (int var = 0; var < 2; var++) {
    auto cfg = [var](Config &c) { c[K_VARIANTE] = var; c[K_BLOCCO_PORTA] = var; };
    Banco b(cfg); b.in.quadro = true; b.gira(5000); V(b.blocco == 0);
    b.radio(); V(b.k.stato() == DISINSERITO); b.gira(60000); V(b.blocco == 0);         // quadro acceso: inserimento rifiutato
    b.in.quadro = false; b.gira(3000); b.radio(); V(b.k.stato() == USCITA); b.in.quadro = true; b.gira(300); V(b.k.stato() == DISINSERITO); b.gira(20000); V(b.blocco == 0);
    Banco d(cfg); d.inserito(); V(d.blocco == 0); d.in.quadro = true; d.gira(20); V(d.k.uscite().blocco == (var == 1)); d.gira(100); V(d.k.uscite().blocco); V(d.conta(E_ALLARME, C_QUADRO) == 1);
    d.gira(400000); V(d.k.uscite().blocco);                                            // resta finche' c'e' il quadro
    d.in.quadro = false; d.gira(200); V(!d.k.uscite().blocco);
    d.in.quadro = true; d.gira(200); V(d.k.uscite().blocco); d.radio(); V(!d.k.uscite().blocco); d.gira(5000); V(!d.k.uscite().blocco); V(d.bloccoPericoloso == 0);
    Banco e(cfg); e.inserito(); e.in.aMassa[0] = true; e.gira(200); V(e.k.uscite().blocco == (var == 1)); e.gira(200000); V(!e.k.uscite().blocco);
    // BLOCCA in marcia
    Banco f(cfg); f.gira(4000); f.in.quadro = true; f.gira(1000); V(f.k.blocca(F_SMS) == IN_ATTESA); f.gira(600000, 50); V(f.blocco == 0 && f.k.stato() == DISINSERITO);
    f.in.quadro = false; f.gira(500); f.in.quadro = true; f.gira(5000); V(f.blocco == 0);   // spegnimento brevissimo: non scatta
    Salvato s = f.k.daSalvare(); Centrale r(f.c); r.avvia(s, f.in, 0, false); for (ms_t q = 20; q < 10000; q += 20) { r.aggiorna(f.in, q); } V(r.attesa() && !r.uscite().blocco && r.stato() == DISINSERITO);
    f.in.quadro = false; f.gira(2500); V(f.k.stato() == INSERITO && !f.k.attesa()); f.in.quadro = true; f.gira(200); V(f.k.uscite().blocco);
    V(f.k.sblocca(F_SMS) == FATTO); V(!f.k.uscite().blocco); f.gira(5000); V(!f.k.uscite().blocco); V(f.bloccoPericoloso == 0);
    // disinserire annulla l'attesa
    Banco g(cfg); g.in.quadro = true; g.gira(1000); g.k.blocca(F_SMS); V(g.k.disinserisci(F_SMS) == FATTO); g.in.quadro = false; g.gira(10000); V(g.k.stato() == DISINSERITO);
    // prova
    Banco p(cfg); p.gira(4000); V(p.k.provaBloccoMotore() == FATTO); p.gira(8000); V(p.blocco >= 4900 && p.blocco <= 5100);
    V(p.k.provaBloccoMotore() == FATTO); p.gira(1000); V(p.k.uscite().blocco); p.in.quadro = true; p.gira(20); V(!p.k.uscite().blocco); V(p.k.provaBloccoMotore() == RIF_QUADRO); p.gira(100); V(p.bloccoPericoloso == 0);
    p.in.quadro = false; p.gira(4000); p.k.provaBloccoMotore(); p.gira(500); p.radio(); V(!p.k.uscite().blocco);
    Banco o(cfg); o.inserito(); V(o.k.provaBloccoMotore() == RIF_STATO); o.in.quadro = true; o.gira(300); V(o.k.uscite().blocco); o.k.impostaOfficina(true, F_WEB); V(!o.k.uscite().blocco && o.k.stato() == DISINSERITO);
    o.in.quadro = false; o.gira(5000); o.radio(); V(o.k.stato() == DISINSERITO); V(o.k.inserisci(F_SMS) == RIF_OFFICINA && o.k.blocca(F_SMS) == RIF_OFFICINA && o.k.provaBloccoMotore() == RIF_OFFICINA); o.gira(10000); V(o.blocco < 400);
  }
  Banco z([](Config &c) { c[K_BLOCCO] = 0; }); z.inserito(); z.in.quadro = true; z.gira(1000); V(z.blocco == 0); V(z.k.stato() == ALLARME);
}

static void varie() {
  puts("frecce, telecomando, 12 V, riavvio, automatismi, traghetto");
  Banco b([](Config &c) { c[K_FR_MODO] = FRECCE_IMPULSO; }); b.gira(4000); b.radio(); b.gira(16000); V(b.impulsi == 2); b.azzera();   // uno accende, uno spegne
  b.in.aMassa[0] = true; b.gira(60000); V(b.impulsi == 1); V(b.k.frecceAttive()); b.gira(100000); V(b.impulsi == 2); b.azzera(); b.radio(); b.gira(5000); V(b.impulsi == 2);
  b.gira(1000); Banco b2([](Config &c) { c[K_FR_MODO] = FRECCE_IMPULSO; }); b2.inserito(); b2.in.aMassa[0] = true; b2.gira(3000); b2.radio(); b2.gira(8000); V(b2.impulsi == 4);   // acceso, spento, lampeggi: sempre pari
  Banco d; d.inserito(); d.in.aMassa[0] = true; d.gira(10000); V(d.k.uscite().frecce && d.impulsi == 1);
  // pulsante nascosto: solo se tenuto 1 s, una volta sola
  Banco e; e.inserito(); e.in.nascosto = true; e.gira(500); V(e.k.stato() == INSERITO); e.gira(800); V(e.k.stato() == DISINSERITO); V(e.conta(E_DISINSERITO) == 1);
  // 12 V staccata e tornata; il ricevitore che si riaccende non disinserisce
  Banco f; f.inserito(); f.in.v12 = false; f.k.batteriaAssente(); f.gira(400000); V(f.conta(E_ALLARME, C_BATTERIA) == 1); V(f.sirena == 0);
  f.in.v12 = true; f.in.telecomando = true; f.gira(1000); f.in.telecomando = false; f.gira(1000); V(f.k.stato() == ALLARME); V(f.sirena > 1000); V(f.conta(E_ALLARME, C_ALIMENTAZIONE) == 1); f.gira(3000); f.radio(); V(f.k.stato() == DISINSERITO);
  Banco f2; f2.inserito(); f2.in.v12 = false; f2.k.batteriaAssente(); f2.gira(140000); f2.in.v12 = true; f2.gira(100000); V(f2.sirena > 75000);  // tornata a fine allarme: suona a lungo lo stesso
  // riavvio
  Banco g; g.inserito(); g.in.aMassa[0] = true; g.gira(1000); Salvato s = g.k.daSalvare(); V(s.stato == INSERITO && s.conteggi[0] == 1);
  Centrale r(g.c); r.avvia(s, g.in, 0, false); V(r.stato() == INSERITO && r.memoria()); for (ms_t q = 20; q < 5000; q += 20) r.aggiorna(g.in, q); V(r.stato() == INSERITO && !r.uscite().blocco && !r.uscite().sirena);
  Centrale r2(g.c); r2.avvia(s, g.in, 0, true); V(r2.stato() == ALLARME);
  Salvato s0; s0.stato = USCITA; Ingressi iq; iq.quadro = true; Centrale r3(g.c); r3.avvia(s0, iq, 0, false); r3.aggiorna(iq, 20); V(r3.stato() == DISINSERITO);
  // inserimento automatico
  auto ca = [](Config &c) { c[K_AUTO_INS] = 5; c[K_REINS] = 2; };
  Banco h(ca); h.gira(900000, 50); V(h.k.stato() == DISINSERITO);                       // senza un viaggio non parte
  h.in.quadro = true; h.gira(900000, 50); V(h.k.stato() == DISINSERITO); h.in.quadro = false; h.in.aMassa[0] = true; h.gira(900000, 50); V(h.k.stato() == DISINSERITO);
  h.in.aMassa[0] = false; h.gira(290000, 50); V(h.k.stato() == DISINSERITO); h.gira(20000, 50); V(h.k.stato() == USCITA); h.gira(20000); V(h.k.stato() == INSERITO);
  h.radio(); h.gira(110000, 50); V(h.k.stato() == DISINSERITO); h.gira(15000, 50); V(h.k.stato() == USCITA); h.gira(20000); h.radio(); h.in.aMassa[0] = true; h.gira(500); h.in.aMassa[0] = false; h.gira(600000, 50); V(h.k.stato() == DISINSERITO);
  Banco h0; h0.in.quadro = true; h0.gira(5000); h0.in.quadro = false; h0.gira(7200000, 100); V(h0.k.stato() == DISINSERITO);
  // traghetto
  Banco i; i.gira(4000); i.k.inserisci(F_WEB, true); i.gira(16000); i.k.movimento(C_INCLINAZIONE); V(i.k.stato() == INSERITO && i.k.traghetto()); i.in.aMassa[0] = true; i.gira(200); V(i.k.stato() == ALLARME); i.radio(); i.in.aMassa[0] = false; i.gira(4000); i.radio(); i.gira(16000); V(!i.k.traghetto()); i.k.movimento(C_INCLINAZIONE); i.gira(20); V(i.k.stato() == ALLARME);
  // telecomando optional: di serie e' spento e l'ingresso non conta, in qualunque stato
  { Config d; d.diSerie(); V(d[K_RADIO] == 0); auto spento = [](Config &x) { x[K_RADIO] = 0; };
    Banco o(spento); o.gira(4000); o.radio(); V(o.k.stato() == DISINSERITO && o.k.telecomandi() == 0); V(o.k.provaTelecomando() == RIF_DISATTIVO && !o.k.ascoltaTelecomando());
    o.k.inserisci(F_WEB); o.gira(16000); V(o.k.stato() == INSERITO); o.radio(); V(o.k.stato() == INSERITO); o.k.disinserisci(F_WEB); o.gira(4000);
    o.in.telecomando = true; o.gira(2000); o.c[K_RADIO] = 1; o.gira(10000); V(o.k.stato() == DISINSERITO && o.k.telecomandi() == 0);   // da NO a SI con l'ingresso gia' a massa
    o.in.telecomando = false; o.gira(1000); V(o.k.stato() == DISINSERITO); o.radio(); V(o.k.stato() == USCITA && o.k.telecomandi() == 1); o.radio(); V(o.k.stato() == DISINSERITO);
    o.k.provaTelecomando(); o.gira(100); V(o.k.ascoltaTelecomando()); o.c[K_RADIO] = 0; o.gira(100); V(!o.k.ascoltaTelecomando()); o.radio(); V(o.k.telecomandi() == 2 && o.k.stato() == DISINSERITO);  // da SI a NO
    o.c[K_RADIO] = 1; o.gira(1000); o.radio(); V(o.k.stato() == DISINSERITO); o.gira(3000); o.radio(); V(o.k.stato() == USCITA); }  // primi 3 s ignorati
  // prova del telecomando: conta e basta
  Banco l; l.gira(4000); l.k.provaTelecomando(); uint32_t n = l.k.telecomandi(); l.radio(); V(l.k.telecomandi() == n + 1 && l.k.stato() == DISINSERITO); l.radio(); V(l.k.stato() == USCITA);
  // oltre i 49,7 giorni di millis() a 32 bit
  Banco m(nullptr, 4294960000ULL); m.gira(4000); m.radio(); m.gira(16000); V(m.k.stato() == INSERITO); m.in.aMassa[0] = true; m.gira(200); V(m.k.stato() == ALLARME); m.gira(151000); V(m.k.stato() == INSERITO);
}

// 12 V assente: sirena, frecce e bobina del blocco non hanno alimentazione, i rele' devono restare a riposo per non consumare la tampone
static void senza12V() {
  puts("12 V assente: rele' a riposo");
  for (int var = 0; var < 2; var++) for (int modo = 0; modo < 2; modo++) {
    Banco b([&](Config &c) { c[K_VARIANTE] = var; c[K_BLOCCO_PORTA] = 1; c[K_FR_MODO] = modo; }); b.inserito();
    b.in.v12 = false; b.k.batteriaAssente(); b.gira(200); b.in.aMassa[0] = true; b.azzera(); b.gira(60000);
    V(b.k.stato() == ALLARME); V(b.sirena == 0 && b.impulsi == 0 && b.blocco == 0);
    b.in.v12 = true; b.gira(100); V(b.k.uscite().blocco);                      // 12 V tornata: il blocco vale subito
    b.gira(6000); V(b.sirena > 0 && b.impulsi > 0);
    Banco d([&](Config &c) { c[K_VARIANTE] = var; c[K_BLOCCO_PORTA] = 1; }); d.inserito(); d.in.v12 = false; d.gira(500);
    d.in.quadro = true; d.gira(200); V(d.k.uscite().blocco);                   // quadro acceso: blocco sempre attivo, anche se la misura dei 12 V e' in ritardo
  }
}

static void batterie() {
  senza12V();
  puts("batterie");
  Config c; c.diSerie(); Batterie b(c); ms_t t = 0; std::map<int, int> n;
  auto g = [&](int va, int vt, ms_t ms) { for (ms_t f = t + ms; t < f;) { t += 200; int e = b.aggiorna(va, vt, t); for (int k = 1; k < 16; k *= 2) if (e & k) n[k]++; } };
  g(12600, 6850, 60000); g(7000, 6850, 2500); g(14200, 6850, 60000); V(n.empty());                 // avviamento
  g(11950, 6850, 590000); V(n[EB_BASSA] == 0); g(11950, 6850, 20000); V(n[EB_BASSA] == 1); V(!b.apSpento());
  g(12200, 6850, 900000); g(11950, 6850, 900000); V(n[EB_BASSA] == 1);                              // un solo SMS
  g(12500, 6850, 290000); V(n[EB_RIPRISTINO] == 0); g(12500, 6850, 20000); V(n[EB_RIPRISTINO] == 1); g(12600, 6850, 3600000); V(n[EB_RIPRISTINO] == 1);
  g(11800, 6850, 610000); V(n[EB_BASSA] == 2 && b.apSpento());
  g(0, 6200, 3400); V(n[EB_ASSENTE] == 1 && !b.presente()); V(b.nuovaAssenza()); V(!b.nuovaAssenza()); g(0, 6200, 7200000); g(0, 5700, 61000); V(n[EB_TAMPONE] == 1); g(0, 5600, 3600000); V(n[EB_TAMPONE] == 1 && n[EB_ASSENTE] == 1);
  g(12100, 6000, 1000); V(b.presente()); g(0, 6000, 4000); V(n[EB_ASSENTE] == 1 && b.nuovaAssenza()); g(12800, 6800, 301000); V(n[EB_RIPRISTINO] == 2 && !b.apSpento()); g(0, 6000, 4000); V(n[EB_ASSENTE] == 2);
}

static void testi() {
  puts("SMS, coordinate, ora, impostazioni");
  V(leggiComando(" stato ").tipo == CMD_STATO); V(leggiComando("Posizione").tipo == CMD_POSIZIONE); V(leggiComando("sirena  off").tipo == CMD_SIRENA_OFF); V(leggiComando("INSERISCI").tipo == CMD_INSERISCI);
  auto d = leggiComando("Disinserisci 407182"); V(d.tipo == CMD_DISINSERISCI && d.codice == "407182" && d.serveCodice); V(leggiComando("BLOCCA").codice.empty() && leggiComando("BLOCCA").serveCodice); V(leggiComando("SBLOCCA 1 2").tipo == CMD_IGNOTO); V(leggiComando("").tipo == CMD_IGNOTO); V(leggiComando("INSERISCI 1").tipo == CMD_IGNOTO);
  V(normalizzaNumero("+39 000 000-0000") == "+390000000000"); V(normalizzaNumero("0039 0000000000") == "+390000000000"); V(normalizzaNumero("0000000000").size() == 0 || normalizzaNumero("0000000000")[0] == '+'); V(normalizzaNumero("Banca") == ""); V(normalizzaNumero("+39\"000000000") == "");
  V(testoSms("è à\x1A\x1B ok") == "e a ok"); V(testoSms(std::string(300, 'a')).size() == 160);
  auto p = leggiGpsInfo("+CGPSINFO: 3113.343286,N,12121.234064,E,250326,072809.33,44.1,0.0,0"); V(p.valida && fabs(p.lat - 31.2223881) < 1e-6 && fabs(p.lon - 121.3539011) < 1e-6); V(p.utc == 1774423689);
  p = leggiGpsInfo("+CGPSINFO:3113.343286,S,12121.234064,W,250326,072809.33,44.1,0.0,"); V(p.valida && p.lat < 0 && p.lon < 0);
  for (auto s : {"+CGPSINFO: ,,,,,,,,", "+CGPSINFO:", "", "+CGPSINFO: 31x3.3,N,1,E,1,1", "+CGPSINFO: 9913.3,N,12121.2,E,250326,072809.33", "+CGPSINFO: 3199.3,N,12121.2,E,250326,072809.33", "+CGPSINFO: 0.0,N,0.0,E,250326,072809.33", "+CGPSINFO: 3113.3,N"}) V(!leggiGpsInfo(s).valida);
  V(utcDaRete("26/12/24,18:40:00+04") == 1798134000); V(utcDaRete("80/01/06,00:00:10+00") == 0); V(utcDaRete("70/01/01,00:00:10+00") == 0); V(utcDaRete("boh") == 0);
  Config c; c.diSerie(); V(c.errore() == -1); c[K_SIRENA] = 180; V(c.errore() == K_SIRENA); c.diSerie(); c[K_PORTE] = 4; V(c.errore() == K_PORTE); c.diSerie(); c[K_V_RIPRISTINO] = 12100; c[K_V_BASSA] = 12100; V(c.errore() == K_V_RIPRISTINO);
  int32_t n; V(leggiIntero("-5", n) && n == -5); V(!leggiIntero("", n) && !leggiIntero("12a", n) && !leggiIntero("99999999999", n));
}

static void spostamento() {
  puts("auto spostata");
  Config c; c.diSerie(); Inseguimento i(c); ms_t t = 1000; i.avvia(t); V(i.gps(t));
  auto fix = [&](double la) { t += 10000; return i.posizione(la, 9.0, t); };
  V(!fix(45) && !fix(45) && !fix(45)); V(i.haRiferimento()); V(!i.gps(t));
  t += 3600000; V(i.gps(t)); V(!fix(45.0005)); V(!i.gps(t));                  // 55 m
  i.sospetto(t); V(i.gps(t)); V(!fix(45)); V(i.gps(t)); V(!fix(45.002)); V(!fix(45)); V(!fix(45.002)); V(fix(45.003)); V(i.furto() && i.gps(t));
  int sms = 1; i.contaSms(1); double la = 45.003; for (int k = 0; k < 2000; k++) { la += 0.001; fix(la); if (i.daInviare(t, 1)) sms++; } V(sms == 20);
  Inseguimento f(c); ms_t q = 1000; f.avvia(q); for (int k = 0; k < 3; k++) f.posizione(45, 9, q += 10000); f.posizione(45.01, 9, q += 10000); f.posizione(45.01, 9, q += 10000); int m = 0; for (int k = 0; k < 500; k++) { f.posizione(45.01, 9, q += 10000); m += f.daInviare(q, 1); } V(m == 0);  // ferma
  V(fabs(distanzaMetri(45, 9, 45.001, 9) - 111.2) < 0.5);
  SensoreMovimento s(c); t = 0; s.riparti(t); int r = 0; auto camp = [&](float x, float z, int n) { for (int k = 0; k < n; k++) r = std::max(r, s.campione(x, 0, z, t += 100)); };
  camp(0, 1, 150); camp(0.0349f, 0.9994f, 300); V(r == 0); camp(0.0872f, 0.9962f, 100); V(r == 1);          // 2 gradi no, 5 si'
  r = 0; s.riparti(t); camp(0, 1, 150); camp(0.5f, 1, 5); camp(0, 1, 200); V(r == 0); for (int k = 0; k < 120; k++) r = std::max(r, s.campione(k % 2 ? 0.2f : -0.2f, 0, 1, t += 100)); V(r == 2);
  // Contenitore montato in qualunque posizione: conta solo la variazione dall'inserimento. p[0] = verso della gravita', p[1] = asse perpendicolare
  const float P[7][2][3] = {{{0, 0, 1}, {1, 0, 0}}, {{0, 0, -1}, {0, 1, 0}}, {{1, 0, 0}, {0, 0, 1}}, {{-1, 0, 0}, {0, 1, 0}}, {{0, 1, 0}, {0, 0, 1}}, {{0, -1, 0}, {1, 0, 0}}, {{0.6f, 0, 0.8f}, {-0.8f, 0, 0.6f}}};
  for (auto &p : P) for (float g : {2.0f, -2.0f, 5.0f, -5.0f}) {
    SensoreMovimento m2(c); ms_t q2 = 0; int es = 0; m2.riparti(q2);
    auto inclina = [&](float gradi, int n) { float co = cosf(gradi / 57.29578f), se = sinf(gradi / 57.29578f); for (int k = 0; k < n; k++) es = std::max(es, m2.campione(p[0][0] * co + p[1][0] * se, p[0][1] * co + p[1][1] * se, p[0][2] * co + p[1][2] * se, q2 += 100)); };
    inclina(0, 150); V(es == 0 && m2.gradi() < 0.1f); inclina(g, 300); V(es == (fabsf(g) > 3 ? 1 : 0));
  }
}

// Modem finto: risponde ai comandi come da manuale
struct Finto {
  Modem m; std::string buf; std::vector<std::string> cmd, inviati; std::map<int, std::pair<std::string, std::string>> sim; bool vivo = true, sm = false, rete = true, fix = true; int errSms = 0; ms_t t = 0; std::deque<std::pair<ms_t, std::string>> out;
  Finto() { m.scrivi = [this](const std::string &s) { if (!vivo || m.taglia()) return; for (char ch : s) riceve(ch); }; m.avvia(0); }
  void di(const std::string &s) { out.push_back({t + 30, s}); }
  void riceve(char ch) {
    if (sm) { if (ch == 0x1A) { sm = false; if (errSms > 0) { errSms--; di("\r\n+CMS ERROR: 500\r\n"); } else { inviati.push_back(buf); di("\r\n+CMGS: 5\r\n\r\nOK\r\n"); } buf.clear(); } else if (ch == 0x1B) { sm = false; buf.clear(); } else buf += ch; return; }
    if (ch != '\r') { if (ch != 0x1B) buf += ch; return; }
    std::string c; c.swap(buf); cmd.push_back(c);
    if (c == "AT+CPIN?") di("\r\n+CPIN: READY\r\n\r\nOK\r\n");
    else if (c.rfind("AT+CMGS=", 0) == 0) { sm = true; di("\r\n> "); }
    else if (c == "AT+CREG?") di(rete ? "\r\n+CREG: 0,1\r\n\r\nOK\r\n" : "\r\n+CREG: 0,2\r\n\r\nOK\r\n");
    else if (c == "AT+CEREG?") di(rete ? "\r\n+CEREG: 0,1\r\n\r\nOK\r\n" : "\r\n+CEREG: 0,2\r\n\r\nOK\r\n");
    else if (c == "AT+CSQ") di("\r\n+CSQ: 21,99\r\n\r\nOK\r\n");
    else if (c == "AT+CCLK?") di("\r\n+CCLK: \"26/12/24,18:40:00+04\"\r\n\r\nOK\r\n");
    else if (c == "AT+CGNSSPWR=1") di("\r\nOK\r\n\r\n+CGNSSPWR: READY!\r\n");
    else if (c == "AT+CGPSINFO") di(fix ? "\r\n+CGPSINFO: 4500.000000,N,00900.000000,E,241226,174000.00,100.0,0.0,0\r\n\r\nOK\r\n" : "\r\n+CGPSINFO: ,,,,,,,,\r\n\r\nOK\r\n");
    else if (c.rfind("AT+CMGR=", 0) == 0) { int i = atoi(c.c_str() + 8); if (sim.count(i)) di("\r\n+CMGR: \"REC UNREAD\",\"" + sim[i].first + "\",\"\",\"26/12/24,18:39:00+04\"\r\n" + sim[i].second + "\r\n\r\nOK\r\n"); else di("\r\n+CMS ERROR: 321\r\n"); }
    else if (c.rfind("AT+CMGD=", 0) == 0) { sim.erase(atoi(c.c_str() + 8)); di("\r\nOK\r\n"); }
    else if (c.rfind("AT+CMGL", 0) == 0) { std::string s; for (auto &x : sim) s += "\r\n+CMGL: " + std::to_string(x.first) + ",\"REC UNREAD\",\"" + x.second.first + "\",\"\",\"26/12/24,18:39:00+04\"\r\n" + x.second.second; di(s + "\r\n\r\nOK\r\n"); }
    else di("\r\nOK\r\n");
  }
  void gira(ms_t ms) { for (ms_t f = t + ms; t < f;) { t += 10; while (!out.empty() && out.front().first <= t) { std::string s = out.front().second; out.pop_front(); if (vivo) for (char ch : s) m.carattere(ch); } m.aggiorna(t); } }
};

static void modem() {
  puts("modem simulato");
  Finto f; f.gira(20000); V(f.m.pronto() && f.m.simOk() && f.m.registrato() && f.m.segnale() == 21); int64_t u = 0; V(f.m.nuovaOra(u) && u == 1798134000); V(!f.m.gpsAcceso());
  f.m.invia("+390000000000", "Allarme è", true); f.gira(3000); V(f.inviati.size() == 1 && f.inviati[0] == "Allarme e");
  f.sim[3] = {"+390000000000", "STATO"}; f.di("\r\n+CMTI: \"SM\",3\r\n"); f.gira(3000); SmsRicevuto s; V(f.m.prossimoSms(s) && s.numero == "+390000000000" && s.testo == "STATO" && s.utc == 1798133940); V(f.sim.empty()); V(!f.m.prossimoSms(s));
  f.sim[1] = {"+390000000001", "OK"}; f.sim[2] = {"Banca", "+CMTI: \"SM\",9"}; f.gira(320000); int n = 0; while (f.m.prossimoSms(s)) n++; V(n == 2 && f.sim.empty()); V(f.m.riavvii() == 0);   // recuperati con l'elenco
  f.m.gpsRichiesto = true; f.gira(15000); Posizione p; V(f.m.gpsAcceso() && f.m.nuovaPosizione(p) && fabs(p.lat - 45) < 1e-9); f.fix = false; f.gira(20000); f.m.nuovaPosizione(p); f.gira(30000); V(!f.m.nuovaPosizione(p)); f.m.gpsRichiesto = false; f.gira(5000); V(!f.m.gpsAcceso());
  f.errSms = 2; f.m.invia("+390000000000", "Prova", true); f.gira(5000); V(f.inviati.size() == 1); f.gira(70000); V(f.inviati.size() == 2 && !f.m.smsFallito());
  f.errSms = 3; f.m.invia("+390000000000", "Prova", true); f.gira(100000); V(f.m.smsFallito() && f.m.inCoda() == 0); f.errSms = 0;
  f.rete = false; f.gira(130000); f.m.invia("+390000000000", "Dopo", true); f.gira(60000); V(f.m.inCoda() == 1); f.rete = true; f.gira(70000); V(f.m.inCoda() == 0 && f.inviati.back() == "Dopo");
  f.m.invia("+390000000000", "Resta", true); f.vivo = false; f.gira(200000); V(f.m.riavvii() >= 1 && f.m.inCoda() == 1); bool visto = false; for (int i = 0; i < 700; i++) { f.gira(100); visto |= f.m.taglia(); } V(visto || f.m.riavvii() >= 1); f.vivo = true; f.sm = false; f.buf.clear(); f.gira(700000); V(f.m.pronto() && f.inviati.back() == "Resta");
  for (int i = 0; i < 40; i++) f.m.invia("+390000000000", "x", i % 2); V(f.m.inCoda() == 20);
}

// Senza argomenti esegue tutto; con un numero da 0 a 7 un solo gruppo (cosi' i gruppi girano in parallelo).
int main(int argc, char **argv) {
  void (*const gruppi[])() = {zone, sirena, blocco, varie, batterie, testi, spostamento, modem};
  for (int i = 0; i < 8; i++) if (argc < 2 || atoi(argv[1]) == i) gruppi[i]();
  printf("\nVerifiche superate: %d, fallite: %d\n", ok, ko); return ko != 0; }
