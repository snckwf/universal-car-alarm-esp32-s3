// Prova su PC della password: compila lo sketch vero (.ino) con le librerie finte della cartella finti/.
// g++ -std=c++17 -fsanitize=address,undefined -I finti -I <cartella sketch> test_accesso.cpp -o test && ./test
#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include <Arduino.h>
#define private public  // le prove guardano la coda degli SMS
#include "antifurto_auto_esp32.ino"
#undef private

static int ok = 0, ko = 0;
#define V(x) do { if (x) ok++; else { ko++; printf("  ERRORE riga %d: %s   [%d %s]\n", __LINE__, #x, server.codice, server.corpo.substr(0, 120).c_str()); } } while (0)
typedef std::map<std::string, std::string> Dati;
static std::string biscotto;
static const std::string P1 = "407182", P2 = "926035", WF = "rete-lunga-di-prova", N1 = "+390000000001", N2 = "+390000000002";

static int chiedi(HTTPMethod m, const char *u, Dati d = {}, bool nostra = true) {
  server.argomenti = d; server.testate.clear();
  if (nostra) server.testate["X-Centralina"] = "1";
  if (!biscotto.empty()) server.testate["Cookie"] = biscotto;
  server.chiama(u, m);
  V(server.risposte == 1 && presi == 0);  // una risposta sola e nessun blocco dimenticato
  return server.codice;
}
static int posta(const char *u, Dati d = {}) { return chiedi(HTTP_POST, u, d); }
static int leggi(const char *u, Dati d = {}) { return chiedi(HTTP_GET, u, d); }
static bool nel(const std::string &s) { return server.corpo.find(s) != std::string::npos; }
static void gira(ms_t ms, ms_t passo = 50) { for (ms_t f = oraFinta + ms; oraFinta < f;) { oraFinta += passo; giroCentrale(); loop(); } }
static void quadro(bool on) { piedini[PIN_QUADRO] = on ? LOW : HIGH; gira(300); }
static void nascosto(ms_t ms) { piedini[PIN_NASCOSTO] = LOW; gira(ms); piedini[PIN_NASCOSTO] = HIGH; gira(300); }
static void telecomando() { piedini[PIN_TELECOMANDO] = LOW; gira(300); piedini[PIN_TELECOMANDO] = HIGH; gira(300); }
static int inUscita(const std::string &n, const std::string &t) { int k = 0; for (auto &u : modem.coda_) k += u.numero == n && u.testo.find(t) != std::string::npos; return k; }
static void sms(const std::string &t, const std::string &da = N1) { modem.ricevuti_.push_back({da, t, 0}); gira(200); }
static int nelRegistro(int tipo) { int n = 0; for (int i = 0; i < regN; i++) n += registro[i].tipo == tipo; return n; }
static int entra(const std::string &p) { biscotto.clear(); int c = posta("/api/accedi", {{"p", p}}); if (c == 200) { std::string s = server.uscita["Set-Cookie"]; biscotto = s.substr(0, s.find(';')); } return c; }
static void riavvia() {  // la memoria resta, tutto il resto riparte
  salvaStato(); salvaRegistro(true);
  guardia = Guardia(); sessioni = Sessioni(); recupero = RecuperoSms(); cred = {}; configurata = false; smsDaVerificare.clear(); modem.coda_.clear(); numero[0] = numero[1] = ""; passRete = "";
  oraFinta += 5000; caricaTutto();
}
static void accensione(ms_t inizio) { oraFinta = inizio; piedini.clear(); prefs.clear(); biscotto.clear(); setup(); gira(4000); }
static void pronta(ms_t inizio = 1000) {  // primo accesso fatto, due numeri salvati, sessione aperta, quadro spento
  accensione(inizio); quadro(true); V(posta("/api/primo", {{"p1", P1}, {"p2", P1}, {"apw", WF}}) == 200); quadro(false); V(entra(P1) == 200);
  V(posta("/api/config", {{"num0", N1}, {"num1", N2}, {"radio", "1"}, {"cod", P1}}) == 200); modem.coda_.clear();
}
static bool dentro() { return leggi("/api/stato") == 200; }

static void regole() {
  puts("regole della password e PBKDF2");
  for (auto s : {"111111", "000000", "123456", "654321", "012345", "890123", "135791", "121212", "123123", "112233", "998877", "12345", "1234567", "12a456", ""}) V(banale(s));
  for (auto s : {"407182", "926035", "123457", "112234", "100000"}) V(!banale(s));
  uint8_t h[32]; const uint8_t atteso[4] = {0x12, 0x0f, 0xb6, 0xcf};  // vettore noto: password / salt / 1 giro
  mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, (const unsigned char *)"password", 8, (const unsigned char *)"salt", 4, 1, 32, h); V(!memcmp(h, atteso, 4));
  V(ugualiCostante(std::string("ab"), std::string("ab")) && !ugualiCostante(std::string("ab"), std::string("ac")) && !ugualiCostante(std::string("ab"), std::string("abc")));
}

static void primoAccesso() {
  puts("primo accesso"); accensione(1000);
  V(leggi("/") == 200); V(leggi("/api/accesso") == 200 && nel("\"primo\":true")); V(leggi("/api/stato") == 401);
  Dati d = {{"p1", P1}, {"p2", P1}, {"apw", WF}};
  V(posta("/api/primo", d) == 409 && !configurata);                         // quadro spento
  bool led = false; int lampi = 0; for (int i = 0; i < 200; i++) { gira(20, 20); bool l = piedini[PIN_LED]; lampi += l && !led; led = l; } V(lampi >= 3 && lampi <= 5);  // due lampi ogni 2 s
  V(posta("/api/comando", {{"c", "inserisci"}}) == 401 && centrale.stato() == DISINSERITO); V(posta("/api/accedi", {{"p", P1}}) == 409); V(posta("/api/nuova", {{"modo", "auto"}, {"p1", P1}, {"p2", P1}}) == 409); V(posta("/api/recupero") == 409);
  numero[0] = N1; sms("BLOCCA 407182"); sms("STATO"); V(inUscita(N1, "primo accesso") == 2 && centrale.stato() == DISINSERITO && !centrale.attesa()); numero[0] = ""; modem.coda_.clear();
  quadro(true); piedini[PIN_NASCOSTO] = LOW; gira(12000); piedini[PIN_NASCOSTO] = HIGH; gira(300); V(!centrale.recuperoAuto());
  auto con = [&](const char *k, const std::string &v) { Dati x = d; x[k] = v; return posta("/api/primo", x); };
  V(chiedi(HTTP_POST, "/api/primo", d, false) == 403); V(con("p1", "123456") == 400); V(con("p2", P2) == 400); V(con("apw", "corta") == 400); V(con("apw", AP_PASSWORD_PREDEFINITA) == 400); V(!configurata);
  V(posta("/api/primo", d) == 200 && configurata); gira(3000); V(WiFi.pass == WF); V(nelRegistro(E_PRIMO_ACCESSO) == 1);
  V(posta("/api/primo", {{"p1", P2}, {"p2", P2}, {"apw", "altra-password"}}) == 401);   // non si rifa'
  V(entra(P2) == 403); V(entra(P1) == 200); V(server.uscita["Set-Cookie"].find("; HttpOnly; SameSite=Strict") != std::string::npos && biscotto.size() == 37); V(dentro());
  riavvia(); V(configurata && !dentro()); V(entra(P1) == 200);
  for (auto &x : prefs.m) if (x.first != "reg") V(x.second.find(P1) == std::string::npos);      // mai in chiaro in memoria
  V(Serial.uscita.find(P1) == std::string::npos);
}

static void senzaSessione() {
  puts("ogni API senza sessione risponde 401"); pronta(); biscotto.clear();
  const std::vector<std::string> aperte = {"/", "/api/accesso", "/api/accedi", "/api/primo", "/api/recupero", "/api/nuova"}; int chiuse = 0;
  auto passata = [&] { for (size_t i = 0; i < server.vie.size(); i++) { auto v = server.vie[i]; if (std::count(aperte.begin(), aperte.end(), v.u)) continue; chiuse++;
    V(chiedi(v.m, v.u.c_str(), {{"c", "disinserisci"}, {"conferma", "RIPRISTINA"}, {"cod", P1}, {"u", "1"}, {"p1", P2}, {"p2", P2}, {"sirena", "20"}}) == 401 && server.corpo == "{\"errore\":\"Accedi con la password\"}"); } };
  passata(); V(chiuse == 8); biscotto = "sess="; passata(); biscotto = "sess=00000000000000000000000000000000"; passata(); biscotto = "altro=1; sess=x"; passata(); printf("  API private controllate: %d in 4 casi\n", chiuse / 4);
  V(guardia.rimasti() == 5 && cfg[K_SIRENA] == 150 && configurata); biscotto.clear();
  V(leggi("/api/accesso") == 200 && server.corpo == "{\"primo\":false,\"resta\":0,\"auto\":0}");
  for (auto u : aperte) for (auto m : {HTTP_GET, HTTP_POST}) { chiedi(m, u.c_str(), {{"p", "1"}}); V(!nel("lat") || u == "/"); V(!nel(N1)); V(!nel("quadro\":")|| u == "/"); }
  V(leggi("/api/accedi", {{"p", P1}}) == 404);                              // password mai in GET
}

static void dopoAccesso() {
  puts("dopo l'accesso: cosa chiede di nuovo la password"); pronta(); gira(3000);
  V(posta("/api/comando", {{"c", "inserisci"}}) == 200); gira(16000); V(centrale.stato() == INSERITO); piedini[PIN_ZONA[0]] = LOW; gira(300); V(centrale.stato() == ALLARME);
  V(posta("/api/comando", {{"c", "sirena"}}) == 200 && posta("/api/comando", {{"c", "disinserisci"}}) == 200); piedini[PIN_ZONA[0]] = HIGH; gira(4000); V(centrale.stato() == DISINSERITO);
  V(posta("/api/config", {{"sirena", "60"}}) == 200 && cfg[K_SIRENA] == 60);
  struct Caso { const char *u; Dati d; std::function<bool()> fatto; };
  std::vector<Caso> casi = {
    {"/api/comando", {{"c", "officina"}, {"v", "1"}}, [] { return centrale.officina(); }}, {"/api/comando", {{"c", "officina"}, {"v", "0"}}, [] { return !centrale.officina(); }},
    {"/api/comando", {{"c", "prova"}, {"v", "blocco"}}, [] { return centrale.provaBlocco(); }}, {"/api/config", {{"rete", "Altra"}}, [] { return nomeRete == "Altra"; }}, {"/api/config", {{"apw", "nuova-password-1"}}, [] { return passRete == "nuova-password-1"; }},
    {"/api/config", {{"num2", "+390000000003"}}, [] { return numero[2] == "+390000000003"; }}, {"/api/config", {{"num2", "0"}}, [] { return numero[2].empty(); }}, {"/api/config", {{"importa", "1"}, {"sirena", "70"}}, [] { return cfg[K_SIRENA] == 70; }}};
  for (auto &c : casi) { bool prima = c.fatto(); V(posta(c.u, c.d) == 403 && nel("\"serve\":true") && c.fatto() == prima); c.d["cod"] = P2; V(posta(c.u, c.d) == 403 && nel("rimasti: 4") && c.fatto() == prima); c.d["cod"] = P1; V(posta(c.u, c.d) == 200 && c.fatto()); }
  V(leggi("/api/config") == 200 && !nel(N1) && !nel("\"cred") && !nel(P1) && !nel("nuova-password-1"));
  V(posta("/api/fabbrica", {{"conferma", "RIPRISTINA"}}) == 403 && configurata);
  V(chiedi(HTTP_POST, "/api/comando", {{"c", "disinserisci"}}, false) == 403);  // manca l'intestazione della nostra pagina
  V(posta("/api/fabbrica", {{"conferma", "RIPRISTINA"}, {"cod", P1}}) == 200 && !prefs.m.count("cred") && !prefs.m.count("num0")); int r = ESP.riavvii; gira(2000); V(ESP.riavvii > r); riavvioA = 0; riavvia(); V(!configurata);
}

static void cambio() {
  puts("cambio password e sessioni"); pronta(); std::string a = biscotto; V(entra(P1) == 200); std::string b = biscotto; V(a != b); biscotto = a; V(dentro());
  V(posta("/api/password", {{"p1", P2}, {"p2", P2}}) == 403); V(posta("/api/password", {{"cod", P1}, {"p1", P2}, {"p2", P1}}) == 400); V(posta("/api/password", {{"cod", P1}, {"p1", "222222"}, {"p2", "222222"}}) == 400); V(posta("/api/password", {{"cod", P2}, {"p1", P2}, {"p2", P2}}) == 403); V(dentro());
  V(posta("/api/password", {{"cod", P1}, {"p1", P2}, {"p2", P2}}) == 200); V(!dentro()); biscotto = b; V(!dentro()); V(entra(P1) == 403 && entra(P2) == 200); V(nelRegistro(E_PASS_CAMBIATA) == 1);
  V(posta("/api/esci") == 200 && server.uscita["Set-Cookie"].find("Max-Age=0") != std::string::npos); V(!dentro());
  // 10 minuti senza toccare la pagina, anche se l'aggiornamento automatico continua
  V(entra(P2) == 200); for (int i = 0; i < 598; i++) { oraFinta += 1000; V(dentro()); } oraFinta += 3000; V(!dentro());
  V(entra(P2) == 200); for (int i = 0; i < 30; i++) { oraFinta += 300000; V(leggi("/api/stato", {{"u", "1"}}) == 200); } oraFinta += 599000; V(leggi("/api/registro") == 200); oraFinta += 600000; V(leggi("/api/registro") == 401);
  std::string primo; for (int i = 0; i < 4; i++) { V(entra(P2) == 200); if (!i) primo = biscotto; oraFinta += 1000; } V(dentro()); biscotto = primo; V(!dentro());  // tre telefoni al massimo
}

static void tentativi() {
  puts("tentativi, blocco, riavvio"); pronta();
  for (int i = 0; i < 4; i++) V(entra(P2) == 403); V(nel("rimasti: 1")); riavvia(); V(guardia.rimasti() == 1);
  V(entra(P2) == 429 && nel("5 min")); V(inUscita(N1, "bloccati per 5 minuti") == 1 && inUscita(N2, "bloccati") == 0); V(entra(P1) == 429); V(leggi("/api/accesso") == 200 && nel("\"resta\":300"));
  sms("DISINSERISCI " + P1); V(inUscita(N1, "Troppi errori") == 1);
  riavvia(); V(entra(P1) == 429); gira(290000, 500); V(entra(P1) == 429); gira(12000, 500); // il blocco riparte intero dopo il riavvio
  for (int i = 0; i < 4; i++) V(entra(P2) == 403); V(entra(P2) == 429 && nel("15 min")); gira(890000, 500); V(entra(P1) == 429); gira(11000, 500); riavvia(); V(!guardia.bloccata(oraFinta));   // finito: un riavvio non lo riaccende
  for (int i = 0; i < 4; i++) V(entra(P2) == 403); V(entra(P2) == 429 && nel("60 min")); gira(3601000, 1000);
  for (int i = 0; i < 5; i++) entra(P2); V(nel("60 min"));
  // il blocco non tocca telecomando e pulsante nascosto
  telecomando(); gira(16000); V(centrale.stato() == INSERITO); nascosto(1500); V(centrale.stato() == DISINSERITO); telecomando(); V(centrale.stato() == USCITA); telecomando(); V(centrale.stato() == DISINSERITO);
  gira(3601000, 1000); V(entra(P1) == 200 && guardia.stato().livello == 0);
  // corrente tolta durante il quinto controllo
  for (int i = 0; i < 4; i++) guardia.prenota(oraFinta); guardia.prenota(oraFinta); salvaGuardia(); riavvia(); V(entra(P1) == 429);
}

static void perSms() {
  puts("comandi SMS con la password"); pronta(); gira(3000);
  sms("BLOCCA " + P1); V(centrale.stato() == INSERITO); sms("DISINSERISCI"); V(inUscita(N1, "Manca la password") == 1 && centrale.stato() == INSERITO && guardia.rimasti() == 5);
  sms("DISINSERISCI " + P2); V(inUscita(N1, "Password errata") == 1 && centrale.stato() == INSERITO); V(entra(P2) == 403 && nel("rimasti: 3"));  // conteggio comune
  sms("DISINSERISCI " + P1, "+390000000009"); V(centrale.stato() == INSERITO && nelRegistro(E_SMS_IGNOTO) == 1);
  sms("DISINSERISCI " + P1, N2); V(centrale.stato() == DISINSERITO && inUscita(N2, "Antifurto disinserito") >= 1);
  for (auto &u : modem.coda_) V(u.testo.find(P1) == std::string::npos && u.testo.find("PIN") == std::string::npos);
}

static std::string codiceInviato() { for (auto i = modem.coda_.rbegin(); i != modem.coda_.rend(); ++i) if (i->testo.rfind("Codice temporaneo ", 0) == 0) return i->testo.substr(18, 6); return ""; }
static void recuperoViaSms() {
  puts("password dimenticata: SMS"); pronta(); std::string vecchia = biscotto; biscotto.clear();
  auto nuova = [](const std::string &t, const std::string &p) { return posta("/api/nuova", {{"modo", "sms"}, {"temp", t}, {"p1", p}, {"p2", p}}); };
  V(nuova("000000", P2) == 403); V(posta("/api/recupero") == 200 && !nel(N1) && !nel("01")); std::string c1 = codiceInviato(); V(seiCifre(c1) && !nel(c1)); V(inUscita(N2, "Codice") == 0);
  V(nuova(c1, "123456") == 400); V(posta("/api/recupero") == 200); std::string c2 = codiceInviato(); V(c1 != c2 && nuova(c1, P2) == 403);    // vale solo l'ultimo
  V(nuova(c2, P2) == 200); V(inUscita(N1, "con il codice SMS") == 1 && inUscita(N2, "con il codice SMS") == 1 && nelRegistro(E_PASS_RECUPERATA) == 1); biscotto = vecchia; V(!dentro());
  V(entra(P1) == 403 && entra(P2) == 200); V(nuova(c2, P1) == 403);                                                                          // una volta sola
  V(posta("/api/recupero") == 200); std::string c3 = codiceInviato(); oraFinta += 600000; V(nuova(c3, P1) == 403); V(posta("/api/recupero") == 429); riavvia(); V(posta("/api/recupero") == 429);
  oraFinta += 86400000; V(posta("/api/recupero") == 200); std::string c4 = codiceInviato(); for (int i = 0; i < 6; i++) nuova("000001", P1); V(server.codice == 429 && nuova(c4, P1) == 429 && posta("/api/recupero") == 429);
  oraFinta += 301000; V(nuova(c4, P1) == 200);                                                                                               // blocco finito, codice ancora valido
  numero[0] = ""; V(posta("/api/recupero") == 409);
  RecuperoSms r; r.avvia({1800000000, 3}, 1000); V(!r.puoChiedere(2000, 1800086399) && r.puoChiedere(2000, 1800086400));                     // con l'ora valida contano le 24 ore vere
}

static void recuperoInAuto() {
  puts("password dimenticata: in auto"); pronta(); std::string vecchia = biscotto; biscotto.clear();
  auto nuova = [](const std::string &p) { return posta("/api/nuova", {{"modo", "auto"}, {"p1", p}, {"p2", p}}); };
  V(nuova(P2) == 409); nascosto(11000); V(!centrale.recuperoAuto());                                      // quadro spento
  quadro(true); nascosto(1500); V(!centrale.recuperoAuto()); nascosto(9500); V(!centrale.recuperoAuto()); nascosto(10200); V(centrale.recuperoAuto() && nelRegistro(E_RECUPERO_AUTO) == 1);
  bool led = false; int lampi = 0; for (int i = 0; i < 100; i++) { gira(20, 20); bool l = piedini[PIN_LED]; lampi += l && !led; led = l; } V(lampi >= 9 && lampi <= 11);
  V(leggi("/api/accesso") == 200 && nel("\"primo\":false") && !nel("\"auto\":0")); V(nuova("111111") == 400);
  quadro(false); V(!centrale.recuperoAuto() && nuova(P2) == 409); quadro(true); V(!centrale.recuperoAuto());  // quadro spento: annullato
  nascosto(10200); gira(301000, 500); V(nuova(P2) == 409);                                                // 5 minuti
  nascosto(10200); for (int i = 0; i < 5; i++) entra("000001"); V(server.codice == 429); V(nuova(P2) == 200);  // vale anche a tentativi bloccati
  V(inUscita(N1, "con il pulsante nascosto") == 1 && inUscita(N2, "con il pulsante nascosto") == 1); V(!centrale.recuperoAuto() && nuova(P1) == 409); biscotto = vecchia; V(!dentro()); V(entra(P2) == 200); V(numero[0] == N1 && passRete == WF);  // il resto non cambia
  // mai da inserito o in allarme: la stessa pressione disinserisce soltanto
  quadro(false); telecomando(); gira(16000); V(centrale.stato() == INSERITO); quadro(true); V(centrale.stato() == ALLARME); nascosto(14000); V(centrale.stato() == DISINSERITO && !centrale.recuperoAuto()); nascosto(10200); V(centrale.recuperoAuto()); quadro(false);
  // con un BLOCCA in attesa non parte
  quadro(true); sms("BLOCCA " + P2); V(centrale.attesa()); nascosto(12000); V(!centrale.recuperoAuto());
}

static void telecomandoOptional() {
  puts("telecomando optional"); pronta(); V(posta("/api/config", {{"radio", "2"}}) == 400); V(posta("/api/config", {{"radio", "0"}}) == 200 && cfg[K_RADIO] == 0);
  prefs.m.erase("cfg"); caricaTutto(); V(cfg[K_RADIO] == 0); biscotto.clear(); V(entra(P1) == 200);          // di serie: NO
  gira(4000); telecomando(); V(centrale.stato() == DISINSERITO && centrale.telecomandi() == 0); V(leggi("/api/stato") == 200 && nel("\"radio\":false"));
  V(posta("/api/comando", {{"c", "prova"}, {"v", "tele"}}) == 409 && !centrale.ascoltaTelecomando()); V(posta("/api/comando", {{"c", "prova"}, {"v", "led"}}) == 200);
  V(posta("/api/comando", {{"c", "inserisci"}}) == 200); gira(16000); V(centrale.stato() == INSERITO); telecomando(); V(centrale.stato() == INSERITO); V(posta("/api/comando", {{"c", "disinserisci"}}) == 200);
  modem.coda_.clear(); std::string b = biscotto; for (int i = 0; i < 5; i++) entra(P2); V(inUscita(N1, "Il pulsante nascosto funziona") == 1 && inUscita(N1, "elecomando") == 0); biscotto = b;
  gira(301000, 500); V(entra(P1) == 200); piedini[PIN_TELECOMANDO] = LOW; gira(1000); V(posta("/api/config", {{"radio", "1"}}) == 200); gira(10000); V(centrale.stato() == DISINSERITO && centrale.telecomandi() == 0);
  riavvia(); V(cfg[K_RADIO] == 1); V(entra(P1) == 200); piedini[PIN_TELECOMANDO] = HIGH; gira(1000); V(centrale.stato() == DISINSERITO);
  V(posta("/api/comando", {{"c", "prova"}, {"v", "tele"}}) == 200); telecomando(); V(centrale.telecomandi() == 1 && centrale.stato() == DISINSERITO); telecomando(); V(centrale.stato() == USCITA);
  telecomando(); numero[0] = N1; modem.coda_.clear(); for (int i = 0; i < 5; i++) entra(P2); V(inUscita(N1, "Telecomando e pulsante nascosto funzionano") == 1);
}

static void oltre49giorni() {
  puts("oltre i 49,7 giorni di millis() a 32 bit"); const ms_t giro = 4294967296ULL;
  pronta(giro - 60000); V(oraFinta < giro); std::string b = biscotto; oraFinta = giro - 5000; V(leggi("/api/stato", {{"u", "1"}}) == 200); oraFinta = giro + 590000; V(dentro()); oraFinta = giro + 595000; V(!dentro());
  pronta(giro - 60000); for (int i = 0; i < 5; i++) entra(P2); V(server.codice == 429 && oraFinta < giro); oraFinta = giro + 200000; V(entra(P1) == 429); oraFinta = giro + 300000; V(entra(P1) == 200);
  pronta(giro - 60000); V(posta("/api/recupero") == 200); std::string c = codiceInviato(); oraFinta = giro + 100000; V(posta("/api/nuova", {{"modo", "sms"}, {"temp", c}, {"p1", P2}, {"p2", P2}}) == 200);
  pronta(giro - 30000); quadro(true); nascosto(10200); V(centrale.recuperoAuto() && oraFinta < giro); gira(30000); V(oraFinta > giro && centrale.recuperoAuto()); V(posta("/api/nuova", {{"modo", "auto"}, {"p1", P2}, {"p2", P2}}) == 200);
}

int main(int argc, char **argv) {
  void (*const gruppi[])() = {regole, primoAccesso, senzaSessione, dopoAccesso, cambio, tentativi, perSms, recuperoViaSms, recuperoInAuto, oltre49giorni, telecomandoOptional};
  for (int i = 0; i < 11; i++) if (argc < 2 || atoi(argv[1]) == i) gruppi[i]();
  printf("\nVerifiche superate: %d, fallite: %d\n", ok, ko);
  return ko != 0;
}
