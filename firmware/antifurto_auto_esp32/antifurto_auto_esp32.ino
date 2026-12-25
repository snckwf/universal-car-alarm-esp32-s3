// ============================================================================
// antifurto_auto_esp32 - Antifurto per auto con ESP32-S3, SMS, GPS e blocco motore
// Autore: Massimiliano Sandrin - https://www.emgi.it          Data: 25/12/2026
// Licenza: MIT
//
// Scheda: ESP32-S3-DevKitC-1 N16R8. Collegamenti: vedi config_pin.h
// FQBN: esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB
// Librerie: solo quelle del core esp32 (WiFi, WebServer, Preferences, Wire)
//
// Un solo firmware per avviamento a chiave o con pulsante start, 3 o 5 porte: si sceglie dalla pagina web.
// Primo avvio: copia secrets.example.h in secrets.h, carica, collegati alla rete, accendi il quadro e apri
// http://192.168.4.1: la pagina fa scegliere la password di 6 cifre e la nuova password Wi-Fi.
//
// File: configurazione.h (limiti), centrale.h (macchina a stati), servizi.h (batterie, GPS, SMS),
//       accesso.h (password, sessioni, tentativi), modem.h (comandi AT), pagina_web.h (interfaccia), config_pin.h (pin)
//
// Il blocco motore agisce solo sull'avviamento. Non collegarlo mai a pompa carburante o accensione.
// ============================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Wire.h>
#include <driver/gpio.h>
#include <esp_task_wdt.h>
#include <esp_timer.h>
#include <esp_random.h>
#if __has_include(<mbedtls/pkcs5.h>)
#include <mbedtls/pkcs5.h>
#else
#include <mbedtls/private/pkcs5.h>  // mbedTLS 4 (core esp32 4.x)
#endif
#include <deque>
#include <time.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif
#include "config_pin.h"
#include "configurazione.h"
#include "centrale.h"
#include "servizi.h"
#include "accesso.h"
#include "modem.h"
#include "pagina_web.h"

constexpr uint32_t WATCHDOG_MS = 20000;
constexpr uint32_t ITERAZIONI = 10000;  // PBKDF2: a 80 MHz dell'ordine del secondo, fuori dal ciclo della centrale
constexpr uint8_t MPU = 0x68;
constexpr int N_REGISTRO = 100;

struct Voce { uint32_t utc, su; uint8_t tipo, causa, fonte, libero; };  // su = secondi dall'avvio
struct PosSalvata { double lat, lon; int64_t utc; };

// --- impostazioni di testo
std::string nomeZona[N_ZONE], numero[N_NUMERI], nomeRete, passRete;
const char *const NOMI_SERIE[N_ZONE] = {"Ant. sinistra", "Ant. destra", "Post. sinistra", "Post. destra", "Portellone", "Cofano"};

Config cfg;
Centrale centrale(cfg);
Batterie batterie(cfg);
Inseguimento inseguimento(cfg);
SensoreMovimento sensore(cfg);
Guardia guardia;          // tentativi, comuni a web e SMS
Sessioni sessioni;
RecuperoSms recupero;
Credenziale cred = {};
bool configurata = false;  // false = primo accesso ancora da fare
Modem modem;
Preferences prefs;
WebServer server(80);
SemaphoreHandle_t mutexStato;

// Tutto lo stato e' condiviso tra il task della centrale e quello della pagina web.
struct Chiuso {
  Chiuso() { xSemaphoreTakeRecursive(mutexStato, portMAX_DELAY); }
  ~Chiuso() { xSemaphoreGiveRecursive(mutexStato); }
};

Voce registro[N_REGISTRO];
uint16_t regN = 0, regTesta = 0;
bool regSporco = false;
ms_t regSalvato = 0;

Salvato ultimoSalvato;
Posizione ultimaPos;
PosSalvata posInMemoria = {0, 0, 0};
bool rifSalvato = false;
int64_t utcBase = 0;
ms_t utcA = 0;
int32_t mvAuto = 12600, mvTampone = 6800;
bool mpuOk = false;
int mpuErrori = 0;
ms_t mpuRiprova = 0;
Causa ultimaCausa = C_NESSUNA;
std::string numeroBlocco;                 // chi ha mandato BLOCCA e aspetta la conferma
std::string attesaPos[N_NUMERI];          // chi ha chiesto POSIZIONE
ms_t attesaPosFino = 0, ultimoIgnoto = 0;
bool wifiAcceso = false;
ms_t wifiForzatoFino = 0, riavvioReteA = 0, riavvioA = 0;
struct SmsDaVerificare { std::string numero; int chi; ComandoSms comando; };
std::deque<SmsDaVerificare> smsDaVerificare;  // comandi con password: li controlla il loop, il ciclo della centrale non aspetta

ms_t adessoMs() { return (ms_t)(esp_timer_get_time() / 1000); }

// ---------------------------------------------------------------- ora (Europa/Roma con ora legale)
int64_t utcAdesso() { return utcBase ? utcBase + (int64_t)(adessoMs() - utcA) / 1000 : 0; }

bool oraLocale(int64_t utc, struct tm &t) {
  if (!utc) return false;
  time_t s = (time_t)utc;
  localtime_r(&s, &t);
  return true;
}

std::string testoOra(int64_t utc) {
  struct tm t;
  char b[24];
  if (!oraLocale(utc, t)) return "";
  strftime(b, sizeof b, "%d/%m %H:%M", &t);
  return b;
}

int minutiLocali() {
  struct tm t;
  return oraLocale(utcAdesso(), t) ? t.tm_hour * 60 + t.tm_min : -1;
}

// ---------------------------------------------------------------- memoria permanente
void salvaStato() {
  if (riavvioA) return;
  Salvato s = centrale.daSalvare();
  if (!memcmp(&s, &ultimoSalvato, sizeof s)) return;
  ultimoSalvato = s;
  prefs.putBytes("stato", &s, sizeof s);
}

void salvaRegistro(bool subito) {
  if (riavvioA || !regSporco || (!subito && adessoMs() - regSalvato < 5000)) return;
  regSporco = false;
  regSalvato = adessoMs();
  prefs.putBytes("reg", registro, sizeof registro);
  prefs.putUInt("regi", (uint32_t)regN << 16 | regTesta);
}

void annota(TipoEvento tipo, uint8_t causa, Fonte fonte) {  // nel registro non entra mai una password
  Voce &v = registro[regTesta];
  v = {(uint32_t)utcAdesso(), (uint32_t)(adessoMs() / 1000), (uint8_t)tipo, causa, (uint8_t)fonte, 0};
  regTesta = (regTesta + 1) % N_REGISTRO;
  if (regN < N_REGISTRO) regN++;
  regSporco = true;
}

std::string leggiTesto(const char *chiave, const char *serie) { return std::string(prefs.getString(chiave, serie).c_str()); }

void caricaTutto() {
  cfg.diSerie();
  Config c;
  if (prefs.getBytesLength("cfg") == sizeof c.v && prefs.getBytes("cfg", c.v, sizeof c.v) == sizeof c.v && c.errore() < 0) cfg = c;
  for (int i = 0; i < N_ZONE; i++) nomeZona[i] = leggiTesto(("zn" + std::to_string(i)).c_str(), NOMI_SERIE[i]);
  for (int i = 0; i < N_NUMERI; i++) numero[i] = leggiTesto(("num" + std::to_string(i)).c_str(), "");
  nomeRete = leggiTesto("rete", AP_NOME_PREDEFINITO);
  passRete = leggiTesto("apw", AP_PASSWORD_PREDEFINITA);
  if (prefs.getBytesLength("reg") == sizeof registro) {
    prefs.getBytes("reg", registro, sizeof registro);
    uint32_t i = prefs.getUInt("regi", 0);
    regN = i >> 16; regTesta = i & 0xFFFF;
    if (regN > N_REGISTRO || regTesta >= N_REGISTRO) regN = regTesta = 0;
  }
  if (prefs.getBytesLength("pos") == sizeof posInMemoria) {
    prefs.getBytes("pos", &posInMemoria, sizeof posInMemoria);
    ultimaPos.valida = posInMemoria.lat != 0 || posInMemoria.lon != 0;
    ultimaPos.lat = posInMemoria.lat; ultimaPos.lon = posInMemoria.lon; ultimaPos.utc = posInMemoria.utc;
  }
  configurata = prefs.getBytesLength("cred") == sizeof cred && prefs.getBytes("cred", &cred, sizeof cred) == sizeof cred && cred.iterazioni > 0;
  centrale.impostaConfigurata(configurata);
  StatoGuardia g;
  if (prefs.getBytesLength("grd") == sizeof g) prefs.getBytes("grd", &g, sizeof g);
  guardia.avvia(g, adessoMs());
  StatoRecupero r;
  if (prefs.getBytesLength("rec") == sizeof r) prefs.getBytes("rec", &r, sizeof r);
  recupero.avvia(r, adessoMs());
}

// ---------------------------------------------------------------- SMS in uscita
std::string testoPosizione() {
  if (!ultimaPos.valida) return "Posizione non disponibile";
  char b[96];
  std::string q = testoOra(ultimaPos.utc);
  bool vecchia = !ultimaPos.utc || !utcAdesso() || utcAdesso() - ultimaPos.utc > 300;
  snprintf(b, sizeof b, "%shttps://maps.google.com/?q=%.5f,%.5f%s%s", vecchia ? "Ultima nota: " : "", ultimaPos.lat, ultimaPos.lon,
           q.empty() ? "" : " del ", q.c_str());
  return b;
}

int destinatari(int avviso) {
  int n = 0;
  for (int i = 0; i < N_NUMERI; i++) if (!numero[i].empty() && (cfg[K_AVVISI + i] & avviso)) n++;
  return n;
}

void avvisa(int avviso, const std::string &testo, bool importante) {
  for (int i = 0; i < N_NUMERI; i++) if (!numero[i].empty() && (cfg[K_AVVISI + i] & avviso)) modem.invia(numero[i], testo, importante);
}

std::string nomeCausa(uint8_t c) {
  if (c < N_ZONE) return nomeZona[c];
  switch (c) {
    case C_QUADRO: return "quadro acceso";
    case C_INCLINAZIONE: return "auto inclinata o sollevata";
    case C_VIBRAZIONE: return "vibrazione prolungata";
    case C_GPS: return "auto spostata";
    case C_BATTERIA: return "12 V auto staccata";
    case C_ALIMENTAZIONE: return "12 V auto tornata";
    default: return "";
  }
}

std::string volt(int32_t mv) { char b[12]; snprintf(b, sizeof b, "%.1f V", mv / 1000.0); return b; }

std::string conOra(const std::string &s) {
  std::string o = testoOra(utcAdesso());
  return o.empty() ? s : s + " " + o;
}

// ---------------------------------------------------------------- eventi della centrale
void seguiMovimento(bool on) {
  sensore.riparti(adessoMs());
  if (on && !centrale.traghetto()) inseguimento.avvia(adessoMs()); else inseguimento.ferma();
  rifSalvato = false;
  prefs.remove("rif");
}

void gestisci(const Evento &e) {
  annota(e.tipo, e.causa, e.fonte);
  Serial.printf("[evento] tipo %u causa %u fonte %u\n", e.tipo, e.causa, e.fonte);
  switch (e.tipo) {
    case E_ALLARME: {
      ultimaCausa = (Causa)e.causa;
      inseguimento.sospetto(adessoMs());
      if (e.causa == C_BATTERIA) break;  // l'SMS parte dal controllo delle batterie
      bool spostata = e.causa == C_INCLINAZIONE || e.causa == C_VIBRAZIONE || e.causa == C_GPS;
      avvisa(spostata ? AVV_SPOSTATA : AVV_ALLARMI, conOra("ALLARME " + nomeCausa(e.causa)) + ". " + testoPosizione(), true);
      break;
    }
    case E_INSERITO:
      avvisa(AVV_INSERIMENTO, conOra(e.fonte == F_AUTOMATICO ? "Antifurto inserito da solo" : "Antifurto inserito"), false);
      break;
    case E_SORVEGLIA:
      seguiMovimento(true);
      if (!numeroBlocco.empty()) {
        modem.invia(numeroBlocco, conOra("Quadro spento: antifurto inserito, avviamento bloccato"), true);
        numeroBlocco.clear();
      }
      break;
    case E_DISINSERITO:
      seguiMovimento(false);
      avvisa(AVV_INSERIMENTO, conOra("Antifurto disinserito"), false);
      break;
    case E_OFFICINA_ON: seguiMovimento(false); numeroBlocco.clear(); break;
    default: break;
  }
}

// ---------------------------------------------------------------- tensioni, movimento, posizione
int32_t leggiMillivolt(uint8_t p, int32_t tara) {
  uint32_t s = 0;
  for (int i = 0; i < 16; i++) s += analogReadMilliVolts(p);
  return (int32_t)(s / 16.0f * RAPPORTO_PARTITORE * tara / 10000.0f);
}

void curaBatterie(ms_t t) {
  mvAuto += (leggiMillivolt(PIN_ADC_AUTO, cfg[K_TARA_AUTO]) - mvAuto) * 2 / 5;
  mvTampone += (leggiMillivolt(PIN_ADC_TAMPONE, cfg[K_TARA_TAMPONE]) - mvTampone) * 2 / 5;
  uint8_t ev = batterie.aggiorna(mvAuto, mvTampone, t);
  if (batterie.nuovaAssenza()) centrale.batteriaAssente();
  if (centrale.officina()) return;  // in officina la batteria si stacca: niente SMS
  if (ev & EB_ASSENTE) {
    annota(E_12V_ASSENTE, C_NESSUNA, F_SISTEMA);
    avvisa(centrale.armato() ? AVV_BATTERIE | AVV_ALLARMI : AVV_BATTERIE, conOra(centrale.armato() ? "ALLARME batteria staccata o fusibile" : "Batteria staccata o fusibile") + ". " + testoPosizione(), true);
  }
  if (ev & EB_BASSA) {
    annota(E_BATT_BASSA, C_NESSUNA, F_SISTEMA);
    avvisa(AVV_BATTERIE, conOra("Batteria auto bassa: " + volt(mvAuto)), true);
  }
  if (ev & EB_TAMPONE) {
    annota(E_TAMPONE_BASSA, C_NESSUNA, F_SISTEMA);
    avvisa(AVV_BATTERIE, conOra("Tampone bassa: " + volt(mvTampone) + ", tra poco mi spengo") + ". " + testoPosizione(), true);
  }
  if (ev & EB_RIPRISTINO) {
    annota(E_BATT_RIPRISTINO, C_NESSUNA, F_SISTEMA);
    avvisa(AVV_BATTERIE, conOra("Batteria auto ripristinata: " + volt(mvAuto)), true);
  }
}

bool mpuScrivi(uint8_t reg, uint8_t v) {
  Wire.beginTransmission(MPU);
  Wire.write(reg);
  Wire.write(v);
  return Wire.endTransmission() == 0;
}

void curaMovimento(ms_t t) {
  if (!mpuOk) {
    if (t < mpuRiprova) return;
    mpuRiprova = t + 30000;
    // risveglio, giroscopi spenti, filtro a 21 Hz, scala +/-2 g
    mpuOk = mpuScrivi(0x6B, 0x00) && mpuScrivi(0x6C, 0x07) && mpuScrivi(0x1A, 0x04) && mpuScrivi(0x1C, 0x00);
    mpuErrori = 0;
    if (mpuOk) sensore.riparti(t);
    return;
  }
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);
  bool letto = Wire.endTransmission(false) == 0 && Wire.requestFrom(MPU, (uint8_t)6) == 6;
  int16_t a[3] = {0, 0, 0};
  if (letto) for (int16_t &x : a) { int alto = Wire.read(); x = (int16_t)(alto << 8 | Wire.read()); }
  if (!letto || (!a[0] && !a[1] && !a[2])) {  // tutto a zero: sensore ripartito e ancora addormentato
    if (++mpuErrori >= 5) { mpuOk = false; mpuRiprova = t; }
    return;
  }
  mpuErrori = 0;
  int r = sensore.campione(a[0] / 16384.0f, a[1] / 16384.0f, a[2] / 16384.0f, t);
  if (r && cfg[K_SENSORE]) centrale.movimento(r == 1 ? C_INCLINAZIONE : C_VIBRAZIONE);
}

void curaPosizione(ms_t t) {
  Posizione p;
  if (modem.nuovaPosizione(p)) {
    if (!p.utc) p.utc = utcAdesso();
    ultimaPos = p;
    if (distanzaMetri(p.lat, p.lon, posInMemoria.lat, posInMemoria.lon) > 100 || p.utc - posInMemoria.utc > 3600) {
      posInMemoria = {p.lat, p.lon, p.utc};
      if (!riavvioA) prefs.putBytes("pos", &posInMemoria, sizeof posInMemoria);
    }
    if (inseguimento.posizione(p.lat, p.lon, t)) {
      inseguimento.contaSms(destinatari(AVV_SPOSTATA));
      centrale.movimento(C_GPS);
    }
    if (inseguimento.haRiferimento() && !rifSalvato) {
      rifSalvato = true;
      double r[2] = {inseguimento.rifLat(), inseguimento.rifLon()};
      if (!riavvioA) prefs.putBytes("rif", r, sizeof r);
    }
    for (std::string &n : attesaPos) if (!n.empty()) { modem.invia(n, testoPosizione(), true); n.clear(); }
    if (inseguimento.daInviare(t, destinatari(AVV_SPOSTATA))) avvisa(AVV_SPOSTATA, "Auto in movimento. " + testoPosizione(), false);
  }
  bool inAttesa = false;
  for (std::string &n : attesaPos) {
    if (n.empty()) continue;
    if (t >= attesaPosFino) { modem.invia(n, "GPS senza segnale. " + testoPosizione(), true); n.clear(); }
    else inAttesa = true;
  }
  modem.gpsRichiesto = inseguimento.gps(t) || inAttesa;
}

// ---------------------------------------------------------------- password
void salvaGuardia() {
  if (riavvioA) return;
  StatoGuardia s = guardia.stato();
  prefs.putBytes("grd", &s, sizeof s);
}

bool deriva(const std::string &codice, const Credenziale &c, uint8_t *impronta) {
  esp_task_wdt_reset();
  return mbedtls_pkcs5_pbkdf2_hmac_ext(MBEDTLS_MD_SHA256, (const unsigned char *)codice.data(), codice.size(), c.sale, sizeof c.sale, c.iterazioni, 32, impronta) == 0;
}

bool nuovaCredenziale(const std::string &codice, Credenziale &c) {
  esp_fill_random(c.sale, sizeof c.sale);
  c.iterazioni = ITERAZIONI;
  return deriva(codice, c, c.impronta);
}

// Un tentativo, dalla pagina o da un SMS. Si chiama solo dal loop e senza tenere lo stato: il calcolo e' lento.
Guardia::Risposta provaCodice(const std::string &dato, Fonte f, bool temporaneo, std::string &msg) {
  Credenziale c = {};
  bool preso;
  Guardia::Risposta r = Guardia::BLOCCATO;
  {
    Chiuso k;
    preso = guardia.prenota(adessoMs());
    if (preso) { salvaGuardia(); c = cred; }
  }
  bool giusto = false;
  if (preso && !temporaneo) {
    uint8_t h[32];
    giusto = seiCifre(dato) && deriva(dato, c, h) && ugualiCostante(h, c.impronta, sizeof h);
  }
  Chiuso k;
  ms_t t = adessoMs();
  if (preso) {
    if (temporaneo) giusto = recupero.usa(dato, t);
    r = guardia.esito(giusto, t);
    salvaGuardia();
    if (r == Guardia::SBAGLIATO) annota(E_PASS_ERRATA, C_NESSUNA, f);
    if (r == Guardia::BLOCCATO) {
      annota(E_PASS_BLOCCATA, C_NESSUNA, f);
      modem.invia(numero[0], conOra("Troppe password errate: pagina web e comandi SMS bloccati per " + std::to_string(guardia.minutiBlocco()) + (cfg[K_RADIO] ? " minuti. Telecomando e pulsante nascosto funzionano" : " minuti. Il pulsante nascosto funziona")), true);
    }
  }
  if (r == Guardia::BLOCCATO) msg = "Troppi errori: riprova tra " + std::to_string((guardia.restano(t) + 59) / 60) + " min";
  else if (r == Guardia::SBAGLIATO) msg = (temporaneo ? "Codice errato o scaduto" : "Password errata") + std::string(", tentativi rimasti: ") + std::to_string(guardia.rimasti());
  return r;
}

// Da chiamare con lo stato chiuso. Chiude tutte le sessioni e azzera tentativi e recuperi.
bool salvaPassword(const Credenziale &c) {
  if (riavvioA || prefs.putBytes("cred", &c, sizeof c) != sizeof c) return false;
  cred = c;
  configurata = true;
  centrale.impostaConfigurata(true);
  centrale.chiudiRecupero();
  recupero.annulla();
  guardia.azzera();
  salvaGuardia();
  sessioni.chiudiTutte();
  smsDaVerificare.clear();
  return true;
}

// ---------------------------------------------------------------- SMS in entrata
const char *const NOMI_STATO[] = {"Disinserito", "Uscita in corso", "Inserito", "Ingresso in corso", "ALLARME"};

std::string riassunto() {
  std::string s = centrale.officina() ? "Officina" : NOMI_STATO[centrale.stato()];
  s += ". Auto " + (batterie.presente() ? volt(mvAuto) : std::string("12 V assente")) + ", tampone " + volt(mvTampone);
  s += centrale.quadro() ? ". Quadro acceso" : ". Quadro spento";
  if (centrale.uscite().blocco) s += ", avviamento bloccato";
  if (centrale.attesa()) s += ", blocco in attesa";
  std::string a;
  for (int i = 0; i < N_ZONE; i++) if (cfg.zonaUsata(i) && centrale.zonaAperta(i)) a += (a.empty() ? "" : ", ") + nomeZona[i];
  return s + (a.empty() ? ". Tutto chiuso" : ". Aperto: " + a);
}

void eseguiComando(const ComandoSms &c, const std::string &chiamante, int chi, ms_t t) {
  auto rispondi = [&](const std::string &s) { modem.invia(chiamante, s, true); };
  switch (c.tipo) {
    case CMD_STATO: rispondi(riassunto()); break;
    case CMD_POSIZIONE:
      attesaPos[chi] = chiamante;
      attesaPosFino = t + 120000;
      break;
    case CMD_INSERISCI: {
      Esito e = centrale.inserisci(F_SMS);
      rispondi(e == FATTO ? "Inserimento avviato" : e == GIA ? "Era gia' inserito" : e == RIF_QUADRO ? "Non inserito: quadro acceso. Per bloccare l'avviamento allo spegnimento usa BLOCCA password" : "Non inserito: modo officina");
      break;
    }
    case CMD_DISINSERISCI:
      numeroBlocco.clear();
      rispondi(centrale.disinserisci(F_SMS) == FATTO ? "Antifurto disinserito" : "Era gia' disinserito");
      break;
    case CMD_SIRENA_OFF: rispondi(centrale.fermaSirena(F_SMS) == FATTO ? "Sirena fermata" : "La sirena non suona"); break;
    case CMD_BLOCCA: {
      Esito e = centrale.blocca(F_SMS);
      if (e == IN_ATTESA) numeroBlocco = chiamante;
      rispondi(e == FATTO ? "Antifurto inserito: a quadro acceso l'avviamento e' bloccato" : e == GIA ? "Antifurto gia' inserito, avviamento bloccato"
               : e == IN_ATTESA ? "Quadro acceso: il blocco scatta quando si spegne" : e == RIF_DISATTIVO ? "Blocco motore escluso nelle impostazioni" : "Rifiutato: modo officina");
      break;
    }
    case CMD_SBLOCCA:
      numeroBlocco.clear();
      rispondi(centrale.sblocca(F_SMS) == FATTO ? "Avviamento libero. L'allarme resta com'era" : "Il blocco non era attivo");
      break;
    default: break;
  }
}

void eseguiSms(const SmsRicevuto &m, ms_t t) {
  int chi = -1;
  for (int i = 0; i < N_NUMERI; i++) if (!numero[i].empty() && numero[i] == m.numero) chi = i;
  if (chi < 0) {  // nessuna risposta agli sconosciuti
    if (!ultimoIgnoto || t - ultimoIgnoto > 60000) annota(E_SMS_IGNOTO, C_NESSUNA, F_SMS);
    ultimoIgnoto = t;
    return;
  }
  auto rispondi = [&](const std::string &s) { modem.invia(m.numero, s, true); };
  if (!configurata) { rispondi("Comando rifiutato: completa prima il primo accesso dalla pagina web"); return; }
  ComandoSms c = leggiComando(m.testo);
  if (c.tipo == CMD_IGNOTO) { rispondi("Comandi: STATO, POSIZIONE, INSERISCI, SIRENA OFF, DISINSERISCI password, BLOCCA password, SBLOCCA password"); return; }
  if (m.utc && utcAdesso() && utcAdesso() - m.utc > 900) { rispondi("Comando ricevuto in ritardo: non eseguito. Rimandalo"); return; }
  if (!c.serveCodice) { eseguiComando(c, m.numero, chi, t); return; }
  if (c.codice.empty()) { rispondi("Manca la password di 6 cifre dopo il comando"); return; }
  if (smsDaVerificare.size() < 5) smsDaVerificare.push_back({m.numero, chi, c});
}

void verificaSms() {  // dal loop
  SmsDaVerificare a;
  {
    Chiuso k;
    if (smsDaVerificare.empty()) return;
    a = smsDaVerificare.front();
    smsDaVerificare.pop_front();
  }
  std::string msg;
  Guardia::Risposta r = provaCodice(a.comando.codice, F_SMS, false, msg);
  Chiuso k;
  if (r == Guardia::GIUSTO) eseguiComando(a.comando, a.numero, a.chi, adessoMs());
  else modem.invia(a.numero, msg, true);
}

// ---------------------------------------------------------------- Wi-Fi
void accendiWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(nomeRete.c_str(), passRete.c_str(), 6, 0, 3);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  wifiAcceso = true;
}

void spegniWifi() {
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiAcceso = false;
}

// ---------------------------------------------------------------- task della centrale: gira ogni 10 ms e non aspetta mai la pagina web
void scriviUscite() {
  const Uscite &u = centrale.uscite();
  digitalWrite(PIN_RELE_SIRENA, u.sirena);
  digitalWrite(PIN_RELE_FRECCE, u.frecce);
  digitalWrite(PIN_RELE_BLOCCO, u.blocco);
  digitalWrite(PIN_LED, u.led);
  digitalWrite(PIN_RELE_MODEM, modem.taglia());
}

Ingressi leggiIngressi() {
  Ingressi in;
  for (int i = 0; i < N_ZONE; i++) in.aMassa[i] = digitalRead(PIN_ZONA[i]) == LOW;
  in.telecomando = digitalRead(PIN_TELECOMANDO) == LOW;
  in.nascosto = digitalRead(PIN_NASCOSTO) == LOW;
  in.quadro = digitalRead(PIN_QUADRO) == LOW;
  in.v12 = batterie.presente();
  in.minuti = minutiLocali();
  return in;
}

void giroCentrale() {
  static ms_t tBatt = 0, tMov = 0;
  Chiuso c;
  ms_t t = adessoMs();
  Ingressi in = leggiIngressi();
  if (in.nascosto) wifiForzatoFino = t + 600000;  // il pulsante nascosto riaccende la pagina web per 10 minuti
  centrale.aggiorna(in, t);
  scriviUscite();

  if (t - tBatt >= 200) { tBatt = t; curaBatterie(t); }
  if (t - tMov >= 100) { tMov = t; curaMovimento(t); }

  for (int i = 0; i < 512 && Serial1.available(); i++) modem.carattere((char)Serial1.read());
  modem.aggiorna(t);
  int64_t u;
  if (modem.nuovaOra(u)) { utcBase = u; utcA = t; }
  if (modem.riavviato()) annota(E_MODEM_RIAVVIO, C_NESSUNA, F_SISTEMA);
  if (modem.smsFallito()) annota(E_SMS_FALLITO, C_NESSUNA, F_SISTEMA);
  SmsRicevuto m;
  if (modem.prossimoSms(m)) eseguiSms(m, t);
  curaPosizione(t);

  Evento e;
  while (centrale.prossimo(e)) gestisci(e);
  scriviUscite();  // un comando appena eseguito vale subito
  salvaStato();
  salvaRegistro(false);
}

void taskCentrale(void *) {
  esp_task_wdt_add(nullptr);
  for (;;) {
    esp_task_wdt_reset();
    giroCentrale();
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

// ---------------------------------------------------------------- API web
std::string js(const std::string &s) {  // testo tra virgolette per il JSON
  std::string o = "\"";
  for (char ch : s) {
    if (ch == '"' || ch == '\\') { o += '\\'; o += ch; }
    else if ((unsigned char)ch < 32) o += ' ';
    else o += ch;
  }
  return o + "\"";
}
const char *b01(bool v) { return v ? "true" : "false"; }

void rispondiJson(int codice, const std::string &s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(codice, "application/json; charset=utf-8", s.c_str());
}
void errore(int codice, const char *msg, const std::string &campo = "") {
  rispondiJson(codice, "{\"errore\":" + js(msg) + (campo.empty() ? "" : ",\"campo\":" + js(campo)) + "}");
}

std::string tokenRicevuto() {
  std::string c = std::string("; ") + server.header("Cookie").c_str() + ";";
  size_t i = c.find("; sess=");
  return i == std::string::npos ? "" : c.substr(i + 7, c.find(';', i + 7) - i - 7);
}
// L'intestazione X-Centralina la manda solo la nostra pagina: un altro sito aperto sul telefono non puo' dare comandi.
bool richiestaNostra() {
  if (server.header("X-Centralina") == "1") return true;
  errore(403, "Richiesta non valida");
  return false;
}
std::string dato(const char *nome) { return std::string(server.arg(nome).c_str()); }

// Per le operazioni delicate la password va scritta di nuovo. false = la risposta e' gia' partita.
bool codiceConfermato() {
  std::string d = dato("cod"), msg;
  if (d.empty()) { rispondiJson(403, "{\"errore\":\"\",\"serve\":true}"); return false; }  // la pagina la chiede e riprova
  Guardia::Risposta r = provaCodice(d, F_WEB, false, msg);
  if (r == Guardia::GIUSTO) return true;
  rispondiJson(r == Guardia::BLOCCATO ? 429 : 403, "{\"errore\":" + js(msg) + (r == Guardia::SBAGLIATO ? ",\"serve\":true}" : "}"));
  return false;
}

bool stampabile(const std::string &s, size_t minimo, size_t massimo) {
  if (s.size() < minimo || s.size() > massimo) return false;
  for (char ch : s) if (ch < 32 || ch > 126) return false;
  return true;
}

// Controlla la nuova password scritta due volte. false = la risposta e' gia' partita.
bool nuovaValida(const std::string &p) {
  if (!seiCifre(p)) errore(400, "La password deve avere 6 cifre", "p1");
  else if (banale(p)) errore(400, "Password troppo facile: niente cifre uguali, in fila o ripetute", "p1");
  else if (p != dato("p2")) errore(400, "Le due password sono diverse", "p2");
  else return true;
  return false;
}

std::string voceJson(const Voce &v) {
  std::string q = testoOra(v.utc);
  if (q.empty()) { char b[24]; snprintf(b, sizeof b, "+%luh %02lum", (unsigned long)(v.su / 3600), (unsigned long)(v.su / 60 % 60)); q = b; }
  return "[" + js(q) + "," + std::to_string(v.tipo) + "," + std::to_string(v.causa) + "," + std::to_string(v.fonte) + "]";
}

void apiStato() {
  std::string s;
  s.reserve(1500);
  {
    Chiuso k;
    char b[160];
    ms_t t = adessoMs();
    s = "{\"stato\":" + std::to_string(centrale.stato()) + ",\"resta\":" + std::to_string(centrale.restano()) + ",\"porte\":" + std::to_string(cfg[K_PORTE]) + ",\"ora\":" + js(testoOra(utcAdesso()));
    s += ",\"causa\":" + js(centrale.stato() == ALLARME ? nomeCausa(ultimaCausa) : "") + ",\"z\":[";
    for (int i = 0; i < N_ZONE; i++) {
      snprintf(b, sizeof b, ",\"p\":%s,\"u\":%s,\"a\":%s,\"s\":%s,\"al\":%s}", b01(cfg.zonaPresente(i)), b01(cfg.zonaUsata(i)), b01(centrale.zonaAperta(i)), b01(centrale.zonaSorvegliata(i)), b01(centrale.zonaInAllarme(i)));
      s += (i ? ",{\"n\":" : "{\"n\":") + js(nomeZona[i]) + b;
    }
    const Uscite &u = centrale.uscite();
    s += std::string("],\"quadro\":") + b01(centrale.quadro()) + ",\"blocco\":" + b01(u.blocco) + ",\"prova\":" + b01(centrale.provaBlocco()) + ",\"sirena\":" + b01(centrale.sirenaInCorso()) + ",\"frecce\":" + b01(centrale.frecceAttive() && batterie.presente());
    s += std::string(",\"attesa\":") + b01(centrale.attesa()) + ",\"sospeso\":" + b01(centrale.sospeso()) + ",\"memoria\":" + b01(centrale.memoria()) + ",\"traghetto\":" + b01(centrale.traghetto()) + ",\"officina\":" + b01(centrale.officina());
    s += std::string(",\"radio\":") + b01(cfg[K_RADIO]) + ",\"tele\":" + std::to_string(centrale.telecomandi()) + ",\"ascolta\":" + b01(centrale.ascoltaTelecomando());
    s += ",\"va\":" + std::to_string(mvAuto) + ",\"vt\":" + std::to_string(mvTampone) + ",\"v12\":" + b01(batterie.presente()) + ",\"bassa\":" + b01(mvAuto < cfg[K_V_BASSA]);
    snprintf(b, sizeof b, ",\"modem\":{\"p\":%s,\"sim\":%s,\"reg\":%s,\"csq\":%d,\"coda\":%u}", b01(modem.pronto()), b01(modem.simOk()), b01(modem.registrato()), modem.segnale(), (unsigned)modem.inCoda());
    s += b;
    snprintf(b, sizeof b, ",\"gps\":{\"on\":%s,\"ok\":%s,\"lat\":%.6f,\"lon\":%.6f,\"quando\":", b01(modem.gpsAcceso()), b01(ultimaPos.valida), ultimaPos.lat, ultimaPos.lon);
    s += b + js(testoOra(ultimaPos.utc)) + "}";
    snprintf(b, sizeof b, ",\"mov\":{\"ok\":%s,\"g\":%d,\"v\":%d}", b01(mpuOk), (int)(sensore.gradi() * 10), sensore.vibrazione());
    s += b;
    s += ",\"ult\":" + (regN ? voceJson(registro[(regTesta + N_REGISTRO - 1) % N_REGISTRO]) : std::string("null"));
    s += ",\"su\":" + std::to_string(t / 1000) + "}";
  }
  rispondiJson(200, s);
}

// ---- senza sessione: solo quello che serve alla schermata di accesso, nessun dato dell'auto
void apiAccesso() {
  bool primo;
  int resta, inAuto;
  {
    Chiuso k;
    primo = !configurata;
    resta = guardia.restano(adessoMs());
    inAuto = centrale.recuperoResta();
  }
  rispondiJson(200, std::string("{\"primo\":") + b01(primo) + ",\"resta\":" + std::to_string(resta) + ",\"auto\":" + std::to_string(inAuto) + "}");
}

void apiAccedi() {
  if (!richiestaNostra()) return;
  if (!configurata) { errore(409, "Primo accesso da completare"); return; }
  std::string msg;
  Guardia::Risposta r = provaCodice(dato("p"), F_WEB, false, msg);
  if (r != Guardia::GIUSTO) { errore(r == Guardia::BLOCCATO ? 429 : 403, msg.c_str()); return; }
  char h[33];
  for (int i = 0; i < 4; i++) snprintf(h + i * 8, 9, "%08lx", (unsigned long)esp_random());
  {
    Chiuso k;
    sessioni.apri(h, adessoMs());
  }
  server.sendHeader("Set-Cookie", (std::string("sess=") + h + "; Path=/; HttpOnly; SameSite=Strict").c_str());
  rispondiJson(200, "{\"ok\":true}");
}

// Primo accesso: solo a quadro acceso, cosi' da fuori nessuno puo' farlo al posto del proprietario.
void apiPrimo() {
  if (configurata) { errore(401, "Accedi con la password"); return; }
  if (!richiestaNostra()) return;
  auto permesso = [] { Chiuso k; return centrale.quadro() && centrale.stato() == DISINSERITO; };
  if (!permesso()) { errore(409, "Accendi il quadro e riprova"); return; }
  std::string p = dato("p1"), w = dato("apw");
  if (!nuovaValida(p)) return;
  if (!stampabile(w, 8, 63)) { errore(400, "Password Wi-Fi da 8 a 63 caratteri, senza accenti", "apw"); return; }
  if (w == passRete || w == AP_PASSWORD_PREDEFINITA) { errore(400, "Scegli una password Wi-Fi diversa da quella iniziale", "apw"); return; }
  Credenziale c = {};
  bool ok = nuovaCredenziale(p, c);
  if (!permesso()) { errore(409, "Quadro spento: accendilo e riprova"); return; }
  if (ok) {
    Chiuso k;
    ok = prefs.putString("apw", w.c_str()) == w.size();  // la password di accesso per ultima: chiude il primo accesso
    if (ok) { passRete = w; riavvioReteA = adessoMs() + 1500; ok = salvaPassword(c); }
    if (ok) annota(E_PRIMO_ACCESSO, C_NESSUNA, F_WEB);
  }
  if (ok) rispondiJson(200, "{\"ok\":true}"); else errore(500, "Memoria non scritta: riprova");
}

// Password dimenticata: codice temporaneo al numero 1 gia' salvato
void apiRecupero() {
  if (!richiestaNostra()) return;
  int codice = 200;
  std::string msg;
  {
    Chiuso k;
    ms_t t = adessoMs();
    if (!configurata) { codice = 409; msg = "Primo accesso da completare"; }
    else if (guardia.bloccata(t)) { codice = 429; msg = "Troppi errori: riprova tra " + std::to_string((guardia.restano(t) + 59) / 60) + " min"; }
    else if (numero[0].empty()) { codice = 409; msg = "Nessun numero salvato: usa il recupero in auto"; }
    else if (!recupero.puoChiedere(t, utcAdesso())) { codice = 429; msg = "Già tre richieste oggi: usa il recupero in auto"; }
    else {
      char b[8];
      snprintf(b, sizeof b, "%06lu", (unsigned long)(esp_random() % 1000000));
      recupero.nuovo(b, t, utcAdesso());
      StatoRecupero s = recupero.stato();
      if (!riavvioA) prefs.putBytes("rec", &s, sizeof s);
      modem.invia(numero[0], std::string("Codice temporaneo ") + b + ", vale 10 minuti. Se non lo hai chiesto tu, qualcuno sta provando a entrare nella pagina web", true);
      annota(E_CODICE_SMS, C_NESSUNA, F_WEB);
    }
  }
  if (codice == 200) rispondiJson(200, "{\"ok\":true}"); else errore(codice, msg.c_str());
}

// Nuova password dopo il recupero: con il codice via SMS, oppure in auto con il pulsante nascosto
void apiNuova() {
  if (!richiestaNostra()) return;
  if (!configurata) { errore(409, "Primo accesso da completare"); return; }
  bool inAuto = dato("modo") == "auto";
  std::string p = dato("p1"), msg;
  auto permesso = [] { Chiuso k; return centrale.recuperoAuto(); };
  if (inAuto && !permesso()) { errore(409, "Tempo scaduto o quadro spento: ripeti la procedura in auto"); return; }
  if (!nuovaValida(p)) return;
  if (!inAuto) {
    Guardia::Risposta r = provaCodice(dato("temp"), F_WEB, true, msg);
    if (r != Guardia::GIUSTO) { errore(r == Guardia::BLOCCATO ? 429 : 403, msg.c_str(), "temp"); return; }
  }
  Credenziale c = {};
  bool ok = nuovaCredenziale(p, c);
  if (inAuto && !permesso()) { errore(409, "Tempo scaduto o quadro spento: ripeti la procedura in auto"); return; }
  if (ok) {
    Chiuso k;
    ok = salvaPassword(c);
    if (ok) {
      annota(E_PASS_RECUPERATA, C_NESSUNA, inAuto ? F_PULSANTE : F_SMS);
      std::string s = conOra(inAuto ? "Password della pagina web cambiata in auto con il pulsante nascosto" : "Password della pagina web cambiata con il codice SMS");
      for (const std::string &x : numero) modem.invia(x, s + ". Se non sei stato tu, controlla l'auto", true);
    }
  }
  if (ok) rispondiJson(200, "{\"ok\":true}"); else errore(500, "Memoria non scritta: riprova");
}

// ---- con la sessione aperta
void apiEsci() {
  {
    Chiuso k;
    sessioni.chiudi(tokenRicevuto());
  }
  server.sendHeader("Set-Cookie", "sess=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict");
  rispondiJson(200, "{\"ok\":true}");
}

void apiPassword() {
  std::string p = dato("p1");
  if (!nuovaValida(p) || !codiceConfermato()) return;
  Credenziale c = {};
  bool ok = nuovaCredenziale(p, c);
  if (ok) {
    Chiuso k;
    ok = salvaPassword(c);
    if (ok) annota(E_PASS_CAMBIATA, C_NESSUNA, F_WEB);
  }
  if (ok) rispondiJson(200, "{\"ok\":true}"); else errore(500, "Memoria non scritta: riprova");
}

void apiComando() {
  String c = server.arg("c"), v = server.arg("v");
  if ((c == "officina" || (c == "prova" && v == "blocco")) && !codiceConfermato()) return;
  int codice = 200;
  const char *msg = "";
  {
    Chiuso k;
    Esito e = FATTO;
    {
      if (c == "inserisci" || c == "traghetto") {
        e = centrale.inserisci(F_WEB, c == "traghetto");
        msg = c == "traghetto" ? "Inserito senza sensore e GPS" : "";
      } else if (c == "disinserisci") { numeroBlocco.clear(); e = centrale.disinserisci(F_WEB); }
      else if (c == "sirena") { e = centrale.fermaSirena(F_WEB); msg = "Sirena fermata"; }
      else if (c == "trovami") e = centrale.trovami();
      else if (c == "officina" && (v == "0" || v == "1")) { centrale.impostaOfficina(v == "1", F_WEB); msg = v == "1" ? "Modo officina attivo" : "Antifurto di nuovo utilizzabile"; }
      else if (c == "prova") {
        msg = "Prova avviata";
        if (v == "tele" && !cfg[K_RADIO]) { codice = 409; msg = "Telecomando non attivo nelle impostazioni"; }
        else if (centrale.stato() != DISINSERITO) e = RIF_STATO;
        else if (v == "sirena") e = centrale.provaSirena();
        else if (v == "led") e = centrale.provaLed();
        else if (v == "frecce") e = centrale.provaFrecce();
        else if (v == "tele") { e = centrale.provaTelecomando(); msg = "Premi il telecomando"; }
        else if (v == "blocco") e = centrale.provaBloccoMotore();
        else if (v == "gps") inseguimento.richiesta(adessoMs(), 180000);
        else if (v == "sensore") { sensore.riparti(adessoMs()); msg = "Riferimento pronto tra 10 s"; }
        else if (v == "sms") {
          int n = 0;
          for (const std::string &x : numero) if (!x.empty()) { modem.invia(x, conOra("SMS di prova. " + riassunto()), false); n++; }
          if (!n) { codice = 409; msg = "Nessun numero salvato"; } else msg = "SMS in coda";
        } else { codice = 400; msg = "Prova sconosciuta"; }
        if (codice == 200 && e == FATTO) annota(E_PROVA, C_NESSUNA, F_WEB);
      } else { codice = 400; msg = "Comando sconosciuto"; }
      if (e != FATTO) {
        codice = 409;
        msg = e == GIA ? "Niente da fare: era già così" : e == RIF_QUADRO ? "Rifiutato: quadro acceso" : e == RIF_OFFICINA ? "Rifiutato: modo officina attivo" : "Rifiutato: serve l'antifurto disinserito";
      }
      scriviUscite();
    }
  }
  if (codice == 200) rispondiJson(200, "{\"ok\":true,\"msg\":" + js(msg) + "}"); else errore(codice, msg);
}

void apiConfigLeggi() {
  std::string s;
  {
    Chiuso k;
    {
      s = "{\"v\":{";
      std::string lim = "},\"lim\":{";
      for (int i = 0; i < N_CAMPI; i++) {
        std::string n = (i ? "," : "") + js(CAMPI[i].nome) + ":";
        s += n + std::to_string(cfg[i]);
        lim += n + "[" + std::to_string(CAMPI[i].minimo) + "," + std::to_string(CAMPI[i].massimo) + "]";
      }
      s += lim + "},\"nomi\":[";
      for (int i = 0; i < N_ZONE; i++) s += (i ? "," : "") + js(nomeZona[i]);
      s += "],\"num\":[";  // dei numeri salvati si vedono solo le ultime due cifre
      for (int i = 0; i < N_NUMERI; i++) s += (i ? "," : "") + js(numero[i].empty() ? "" : "•••• " + numero[i].substr(numero[i].size() - 2));
      s += "],\"rete\":" + js(nomeRete) + "}";
    }
  }
  rispondiJson(200, s);
}

// Tiene solo sequenze UTF-8 valide da 1 a 3 byte, niente caratteri di controllo, al massimo "massimo" caratteri.
std::string pulisci(const String &t, int massimo) {
  std::string s = t.c_str(), o;
  int n = 0;
  for (size_t i = 0; i < s.size() && n < massimo;) {
    unsigned char a = s[i];
    size_t l = a < 0x80 ? 1 : (a >= 0xC2 && a < 0xE0) ? 2 : (a >= 0xE1 && a < 0xED) ? 3 : 0;
    bool ok = l && i + l <= s.size() && !(l == 1 && (a < 32 || a == 127));
    for (size_t k = 1; ok && k < l; k++) ok = ((unsigned char)s[i + k] & 0xC0) == 0x80;
    if (ok) { o += s.substr(i, l); n++; i += l; } else i++;
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  while (!o.empty() && o[0] == ' ') o.erase(0, 1);
  return o;
}

// Prima passata: controlla tutto. Se cambiano rete Wi-Fi o numeri, o e' un'importazione, chiede la password e ripassa.
void scriviConfig(bool confermato) {
  int codice = 200;
  bool delicato = server.arg("importa") == "1";
  const char *msg = "";
  std::string campo;
  bool cambiaRete = false;
  auto no = [&](const char *m, const std::string &c) { if (codice == 200) { codice = 400; msg = m; campo = c; } };
  {
    Chiuso k;
    if (centrale.stato() != DISINSERITO) { codice = 409; msg = "Si salva solo ad antifurto disinserito"; }
    else {
      // Si controlla tutto su una copia: se un valore non va bene non cambia niente.
      Config c = cfg;
      std::string nn[N_ZONE], nu[N_NUMERI], re = nomeRete, pw = passRete;
      for (int i = 0; i < N_CAMPI; i++) {
        if (!server.hasArg(CAMPI[i].nome)) continue;
        if (!leggiIntero(server.arg(CAMPI[i].nome).c_str(), c[i])) no("Valore non numerico", CAMPI[i].nome);
      }
      int e = c.errore();
      if (e >= 0) no(e == K_V_RIPRISTINO ? "Il ripristino deve stare almeno 0,1 V sopra le altre soglie" : "Valore fuori dai limiti", CAMPI[e].nome);
      for (int i = 0; i < N_ZONE; i++) {
        String a = "zn" + String(i);
        nn[i] = server.hasArg(a) ? pulisci(server.arg(a), 16) : nomeZona[i];
        if (nn[i].empty()) nn[i] = NOMI_SERIE[i];
      }
      for (int i = 0; i < N_NUMERI; i++) {
        String a = "num" + String(i);
        nu[i] = numero[i];
        if (!server.hasArg(a)) continue;
        if (server.arg(a) == "0") { nu[i].clear(); continue; }
        nu[i] = normalizzaNumero(server.arg(a).c_str());
        if (nu[i].empty()) no("Numero non valido: usa il prefisso, per esempio +39", a.c_str());
      }
      if (server.hasArg("rete")) { re = server.arg("rete").c_str(); if (!stampabile(re, 1, 31)) no("Nome della rete non valido", "rete"); }
      if (server.hasArg("apw")) { pw = server.arg("apw").c_str(); if (!stampabile(pw, 8, 63)) no("Password da 8 a 63 caratteri, senza accenti", "apw"); }
      cambiaRete = re != nomeRete || pw != passRete;
      delicato = delicato || cambiaRete;
      for (int i = 0; i < N_NUMERI; i++) delicato = delicato || nu[i] != numero[i];
      if (codice == 200 && (confermato || !delicato)) {
        cfg = c;
        prefs.putBytes("cfg", cfg.v, sizeof cfg.v);
        for (int i = 0; i < N_ZONE; i++) if (nn[i] != nomeZona[i]) { nomeZona[i] = nn[i]; prefs.putString(("zn" + std::to_string(i)).c_str(), nn[i].c_str()); }
        for (int i = 0; i < N_NUMERI; i++) if (nu[i] != numero[i]) { numero[i] = nu[i]; prefs.putString(("num" + std::to_string(i)).c_str(), nu[i].c_str()); }
        if (cambiaRete) { nomeRete = re; passRete = pw; prefs.putString("rete", re.c_str()); prefs.putString("apw", pw.c_str()); riavvioReteA = adessoMs() + 1500; }
        annota(E_CONFIG, C_NESSUNA, F_WEB);
      }
    }
  }
  if (codice != 200) errore(codice, msg, campo);
  else if (delicato && !confermato) { if (codiceConfermato()) scriviConfig(true); }
  else rispondiJson(200, std::string("{\"ok\":true,\"rete\":") + b01(cambiaRete) + "}");
}
void apiConfigScrivi() { scriviConfig(false); }

void apiFabbrica() {
  if (server.arg("conferma") != "RIPRISTINA") { errore(400, "Manca la conferma"); return; }
  if (!codiceConfermato()) return;
  int codice = 200;
  const char *msg = "";
  {
    Chiuso k;
    if (centrale.stato() != DISINSERITO) { codice = 409; msg = "Solo ad antifurto disinserito"; }
    else { riavvioA = adessoMs() + 1500; prefs.clear(); }
  }
  if (codice == 200) rispondiJson(200, "{\"ok\":true}"); else errore(codice, msg);
}

void apiRegistro() {
  std::string s = "{\"r\":[";
  {
    Chiuso k;
    for (int i = 0; i < regN; i++) s += (i ? "," : "") + voceJson(registro[(regTesta + 2 * N_REGISTRO - 1 - i) % N_REGISTRO]);
  }
  rispondiJson(200, s + "]}");
}

// Tutte le API passano da qui, tranne quelle della schermata di accesso: senza sessione rispondono solo 401.
void privata(const char *indirizzo, HTTPMethod metodo, void (*f)()) {
  server.on(indirizzo, metodo, [metodo, f] {
    bool aperta;
    {
      Chiuso k;
      // la pagina chiede lo stato ogni secondo: tiene viva la sessione solo se qualcuno l'ha toccata (u=1)
      bool persona = f != apiStato || server.arg("u") == "1";
      aperta = configurata && sessioni.valida(tokenRicevuto(), adessoMs(), persona);
    }
    if (!aperta) errore(401, "Accedi con la password");
    else if (metodo == HTTP_GET || richiestaNostra()) f();
  });
}

void apriServer() {
  const char *intestazioni[] = {"Cookie", "X-Centralina"};
  server.collectHeaders(intestazioni, 2);
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-cache");
    server.sendHeader("X-Frame-Options", "DENY");
    server.send_P(200, "text/html; charset=utf-8", PAGINA_WEB);
  });
  server.on("/api/accesso", HTTP_GET, apiAccesso);
  server.on("/api/accedi", HTTP_POST, apiAccedi);
  server.on("/api/primo", HTTP_POST, apiPrimo);
  server.on("/api/recupero", HTTP_POST, apiRecupero);
  server.on("/api/nuova", HTTP_POST, apiNuova);
  privata("/api/stato", HTTP_GET, apiStato);
  privata("/api/registro", HTTP_GET, apiRegistro);
  privata("/api/config", HTTP_GET, apiConfigLeggi);
  privata("/api/config", HTTP_POST, apiConfigScrivi);
  privata("/api/comando", HTTP_POST, apiComando);
  privata("/api/password", HTTP_POST, apiPassword);
  privata("/api/esci", HTTP_POST, apiEsci);
  privata("/api/fabbrica", HTTP_POST, apiFabbrica);
  server.onNotFound([] { errore(404, "Pagina non trovata"); });
  server.begin();
}

// ---------------------------------------------------------------- avvio
void setup() {
  for (uint8_t p : {PIN_RELE_BLOCCO, PIN_RELE_SIRENA, PIN_RELE_FRECCE, PIN_RELE_MODEM, PIN_LED}) {
    gpio_set_level((gpio_num_t)p, 0);  // prima il livello, poi l'uscita: i rele' restano a riposo
    pinMode(p, OUTPUT);
    digitalWrite(p, LOW);
  }
  for (uint8_t p : PIN_ZONA) pinMode(p, INPUT);  // resistenze di pull-up esterne da 47k
  pinMode(PIN_QUADRO, INPUT);                    // pull-up esterno da 47k sul collettore
  pinMode(PIN_TELECOMANDO, INPUT_PULLUP);
  pinMode(PIN_NASCOSTO, INPUT_PULLUP);

  setCpuFrequencyMhz(80);
  Serial.begin(115200);
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);  // Europa/Roma
  tzset();
  mutexStato = xSemaphoreCreateRecursiveMutex();

  esp_task_wdt_config_t w = {};
  w.timeout_ms = WATCHDOG_MS;
  w.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&w) != ESP_OK) esp_task_wdt_init(&w);
  esp_task_wdt_add(nullptr);

  analogSetPinAttenuation(PIN_ADC_AUTO, ADC_11db);
  analogSetPinAttenuation(PIN_ADC_TAMPONE, ADC_11db);
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.setTimeOut(20);
  Serial1.setRxBufferSize(1024);
  Serial1.begin(115200, SERIAL_8N1, PIN_MODEM_RX, PIN_MODEM_TX);
  modem.scrivi = [](const std::string &s) { Serial1.write((const uint8_t *)s.data(), s.size()); };

  prefs.begin("centralina", false);
  caricaTutto();
  mvAuto = leggiMillivolt(PIN_ADC_AUTO, cfg[K_TARA_AUTO]);
  mvTampone = leggiMillivolt(PIN_ADC_TAMPONE, cfg[K_TARA_TAMPONE]);

  Salvato s;
  if (prefs.getBytesLength("stato") == sizeof s) prefs.getBytes("stato", &s, sizeof s);
  ultimoSalvato = s;
  ms_t t = adessoMs();
  annota(E_AVVIO, C_NESSUNA, F_SISTEMA);
  centrale.avvia(s, leggiIngressi(), t, esp_reset_reason() == ESP_RST_POWERON);
  if (centrale.armato() && !centrale.traghetto()) {  // il confronto riparte dalla posizione di prima del riavvio
    inseguimento.avvia(t);
    double r[2];
    if (prefs.getBytesLength("rif") == sizeof r && prefs.getBytes("rif", r, sizeof r) == sizeof r) { inseguimento.riferimento(r[0], r[1]); rifSalvato = true; }
  }
  sensore.riparti(t);
  modem.avvia(t);

  accendiWifi();
  apriServer();
  xTaskCreatePinnedToCore(taskCentrale, "centrale", 12288, nullptr, 3, nullptr, 1);
}

// Il loop serve la pagina web, il Wi-Fi e il controllo delle password, che dura circa un secondo.
void loop() {
  esp_task_wdt_reset();
  ms_t t = adessoMs();
  bool spento, forzato, rete = false, riavvia = false;
  {
    Chiuso k;
    spento = batterie.apSpento();
    forzato = t < wifiForzatoFino;
    if (riavvioReteA && t >= riavvioReteA) { riavvioReteA = 0; rete = true; }
    riavvia = riavvioA && t >= riavvioA;
    if (guardia.aggiorna(t)) salvaGuardia();
  }
  if (riavvia) ESP.restart();
  bool vuole = !spento || forzato;
  if (rete && wifiAcceso) { spegniWifi(); accendiWifi(); }
  if (vuole != wifiAcceso) {
    if (vuole) accendiWifi(); else spegniWifi();
    Chiuso k;
    annota(vuole ? E_AP_ACCESO : E_AP_SPENTO, C_NESSUNA, F_SISTEMA);
  }
  verificaSms();
  if (wifiAcceso) server.handleClient();
  vTaskDelay(pdMS_TO_TICKS(wifiAcceso ? 2 : 50));
}
