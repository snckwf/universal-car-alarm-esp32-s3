// modem.h - Modem A7670E (SIMCom serie A76XX): SMS, GNSS, ora di rete. Tutto senza attese bloccanti.
// Sintassi verificata sul manuale "A76XX Series AT Command Manual V1.09" e sulla wiki Waveshare dell'A7670E Cat-1/GNSS HAT.
// File senza dipendenze da Arduino: i caratteri entrano da carattere(), i comandi escono dalla funzione "scrivi".
#pragma once
#include "servizi.h"
#include <deque>
#include <functional>

struct SmsRicevuto { std::string numero, testo; int64_t utc; };

class Modem {
 public:
  std::function<void(const std::string &)> scrivi;
  bool gpsRichiesto = false;

  bool taglia() const { return fase_ == SPENTO; }          // true = rele' eccitato, modem senza 5 V
  bool pronto() const { return fase_ == PRONTO; }
  bool simOk() const { return simOk_; }
  bool registrato() const { return creg_ || cereg_; }
  int segnale() const { return csq_; }                     // 0-31, 99 = sconosciuto
  bool gpsAcceso() const { return gps_; }
  size_t inCoda() const { return coda_.size(); }
  uint32_t riavvii() const { return riavvii_; }

  bool prossimoSms(SmsRicevuto &s) { if (ricevuti_.empty()) return false; s = ricevuti_.front(); ricevuti_.pop_front(); return true; }
  bool nuovaPosizione(Posizione &p) { if (!posNuova_) return false; posNuova_ = false; p = pos_; return true; }
  bool nuovaOra(int64_t &u) { if (!utc_) return false; u = utc_; utc_ = 0; return true; }
  bool smsFallito() { bool v = fallito_; fallito_ = false; return v; }
  bool riavviato() { bool v = riavviato_; riavviato_ = false; return v; }

  // importante = allarmi e batterie: se la coda e' piena si sacrificano prima gli altri messaggi
  void invia(const std::string &numero, const std::string &testo, bool importante) {
    if (numero.empty()) return;
    if (coda_.size() >= 20) {
      size_t i = inviando() ? 1 : 0, k = i;
      while (k < coda_.size() && coda_[k].importante) k++;
      if (k >= coda_.size()) { if (!importante) return; k = i; }
      coda_.erase(coda_.begin() + k);
      fallito_ = true;
    }
    coda_.push_back({numero, testoSms(testo), importante, 0, 0});
  }

  void avvia(ms_t t) { fase_ = AVVIO; inizioFase_ = t; prossimo_ = t + 3000; }

  void carattere(char ch) {
    if (op_ == O_PROMPT && riga_.empty() && ch == '>') {
      op_ = O_INVIO; scade_ = ora_ + 60000;
      scrivi(coda_.front().testo + "\x1A");
      return;
    }
    if (ch == '\n' || ch == '\r') { std::string r; r.swap(riga_); if (!r.empty()) riga(r); }
    else if (riga_.size() < 400) riga_ += ch;
  }

  void aggiorna(ms_t t) {
    ora_ = t;
    if (op_ != O_NIENTE && t >= scade_) scaduto();
    switch (fase_) {
      case SPENTO:
        if (t - inizioFase_ >= 5000) { fase_ = AVVIO; inizioFase_ = t; prossimo_ = t + 3000; }
        break;
      case AVVIO:
        if (op_ != O_NIENTE || t < prossimo_) break;
        // Se il modem non parte si riprova ogni 45 s, poi ogni 10 minuti per non consumare la tampone.
        if (t - inizioFase_ > (falliti_ < 3 ? 45000u : 600000u)) { falliti_++; riavvia(); break; }
        comando("AT", O_PROVA, 1000);
        break;
      case INIZIO:
        if (op_ == O_NIENTE && t >= prossimo_) comando(PASSI[passo_], O_INIZIO, 9000);
        break;
      case PRONTO: if (op_ == O_NIENTE && t >= prossimo_) scegli(); break;
    }
  }

 private:
  enum Fase { SPENTO, AVVIO, INIZIO, PRONTO };
  enum Op { O_NIENTE, O_PROVA, O_INIZIO, O_PROMPT, O_INVIO, O_LEGGI, O_CANCELLA, O_ELENCO, O_RETE, O_SEGNALE, O_ORA, O_GPS_ON, O_GPS_OFF, O_GPS_INFO };
  struct Uscente { std::string numero, testo; bool importante; int tentativi; ms_t quando; };
  static constexpr int N_PASSI = 7;
  static constexpr const char *PASSI[N_PASSI] = {
    "ATE0", "AT+CPIN?", "AT+CMGF=1", "AT+CSCS=\"IRA\"", "AT+CPMS=\"SM\",\"SM\",\"SM\"", "AT+CNMI=2,1,0,0,0", "AT+CTZU=1"};

  bool inviando() const { return op_ == O_PROMPT || op_ == O_INVIO; }
  void comando(const std::string &s, Op op, ms_t attesa) { op_ = op; scade_ = ora_ + attesa; riga_.clear(); scrivi(s + "\r"); }

  void riavvia() {
    fase_ = SPENTO; inizioFase_ = ora_; op_ = O_NIENTE; riga_.clear();
    gps_ = gpsPronto_ = simOk_ = creg_ = cereg_ = false;
    csq_ = 99; passo_ = tentPasso_ = scaduti_ = 0;
    daLeggere_.clear(); daCancellare_.clear();
    riavvii_++; riavviato_ = true;
  }

  void scaduto() {
    Op op = op_;
    op_ = O_NIENTE;
    if (op == O_PROVA) { prossimo_ = ora_ + 1000; return; }
    if (op == O_PROMPT || op == O_INVIO) { scrivi("\x1B"); esitoInvio(false); }
    if (op == O_LEGGI) daLeggere_.pop_front();
    if (op == O_CANCELLA) daCancellare_.pop_front();
    prossimo_ = ora_ + 500;
    if (++scaduti_ >= 3) riavvia();
  }

  void esitoInvio(bool ok) {
    if (coda_.empty()) return;
    Uscente &u = coda_.front();
    if (ok) { coda_.pop_front(); return; }
    if (++u.tentativi >= 3) { coda_.pop_front(); fallito_ = true; }
    else u.quando = ora_ + 30000;
  }

  void fine(bool ok) {
    Op op = op_;
    op_ = O_NIENTE;
    scaduti_ = 0;
    prossimo_ = ora_ + 150;  // le righe rimaste di questa risposta si perdono qui, non nel comando dopo
    switch (op) {
      case O_PROVA: if (ok) { fase_ = INIZIO; passo_ = tentPasso_ = 0; falliti_ = 0; } break;
      case O_INIZIO:
        if (PASSI[passo_][3] == 'C' && PASSI[passo_][4] == 'P' && PASSI[passo_][5] == 'I') ok = ok && simOk_;  // AT+CPIN?
        if (ok) { tentPasso_ = 0; if (++passo_ >= N_PASSI) entraPronto(); }
        else if (++tentPasso_ >= 10) { simOk_ = false; entraPronto(); }  // senza SIM il GPS funziona lo stesso
        else prossimo_ = ora_ + 2000;
        break;
      case O_PROMPT: case O_INVIO: esitoInvio(ok && op == O_INVIO); break;
      case O_LEGGI: {
        int i = daLeggere_.front();
        daLeggere_.pop_front();
        if (corpo_) {
          // se la cancellazione non riesce lo stesso messaggio non va eseguito due volte
          if (sms_.numero != ultimo_.numero || sms_.testo != ultimo_.testo || sms_.utc != ultimo_.utc) ricevuti_.push_back(sms_);
          ultimo_ = sms_;
          daCancellare_.push_back(i);
        }
        break;
      }
      case O_CANCELLA: daCancellare_.pop_front(); break;
      case O_GPS_ON: if (ok) { gps_ = true; gpsPronto_ = false; gpsDa_ = ora_; tGps_ = ora_; } else prossimo_ = ora_ + 2000; break;
      case O_ELENCO: if (!daLeggere_.empty()) tElenco_ = ora_ > 285000 ? ora_ - 285000 : 1; break;  // ricontrolla dopo 15 s
      case O_GPS_OFF: gps_ = gpsPronto_ = false; break;
      default: break;
    }
  }

  void entraPronto() {
    fase_ = PRONTO;
    gps_ = !gpsRichiesto;  // dopo un riavvio dell'ESP32 il GPS del modem puo' essere rimasto acceso: il comando va mandato comunque
    gpsPronto_ = false;
    tRete_ = tOra_ = tElenco_ = 0; senzaReteDa_ = ora_; inizioFase_ = ora_;
  }

  void scegli() {
    if (!simOk_ && ora_ - inizioFase_ >= 300000) { fase_ = INIZIO; passo_ = tentPasso_ = 0; return; }
    if (registrato()) senzaReteDa_ = ora_;
    else if (simOk_ && ora_ - senzaReteDa_ >= 3600000 && !gpsRichiesto) { riavvia(); return; }  // un'ora senza rete
    if (simOk_) {
      if (!daLeggere_.empty()) { corpo_ = false; sms_ = {}; comando("AT+CMGR=" + std::to_string(daLeggere_.front()), O_LEGGI, 9000); return; }
      if (!daCancellare_.empty()) { comando("AT+CMGD=" + std::to_string(daCancellare_.front()), O_CANCELLA, 9000); return; }
    }
    if (gpsRichiesto != gps_ && ora_ >= tGpsCambio_) {
      tGpsCambio_ = ora_ + 5000;
      if (gpsRichiesto) comando("AT+CGNSSPWR=1", O_GPS_ON, 12000); else comando("AT+CGNSSPWR=0", O_GPS_OFF, 12000);
      return;
    }
    if (simOk_ && registrato() && !coda_.empty()) {
      if (ora_ < coda_.front().quando && coda_.size() > 1) { coda_.push_back(coda_.front()); coda_.pop_front(); }  // intanto passa al prossimo
      if (ora_ >= coda_.front().quando) { comando("AT+CMGS=\"" + coda_.front().numero + "\"", O_PROMPT, 10000); return; }
    }
    if (tocca(tRete_, registrato() ? 60000 : 10000)) { turno_ = !turno_; comando(turno_ ? "AT+CREG?" : "AT+CEREG?", O_RETE, 9000); tSegnale_ = 0; return; }
    if (tocca(tSegnale_, 60000)) { comando("AT+CSQ", O_SEGNALE, 9000); return; }
    if (tocca(tOra_, oraOk_ ? 600000 : 20000)) { comando("AT+CCLK?", O_ORA, 9000); return; }
    if (simOk_ && tocca(tElenco_, 300000)) { comando("AT+CMGL=\"ALL\"", O_ELENCO, 20000); return; }  // SMS arrivati a modem occupato
    if (gps_ && !gpsPronto_ && ora_ - gpsDa_ >= 20000) gpsPronto_ = true;  // firmware senza l'avviso READY
    if (gps_ && gpsPronto_ && tocca(tGps_, 10000)) comando("AT+CGPSINFO", O_GPS_INFO, 9000);
  }

  bool tocca(ms_t &ultimo, ms_t ogni) { if (ultimo && ora_ - ultimo < ogni) return false; ultimo = ora_ ? ora_ : 1; return true; }

  static bool inizia(const std::string &s, const char *p) { return s.rfind(p, 0) == 0; }

  void segnaDaLeggere(int i) {
    if (i < 0 || i > 255 || daLeggere_.size() > 60) return;
    for (int k : daLeggere_) if (k == i) return;
    for (int k : daCancellare_) if (k == i) return;
    daLeggere_.push_back(i);
  }

  void riga(const std::string &r) {
    if (op_ == O_LEGGI && corpo_ && sms_.testo.empty() && r != "OK") { sms_.testo = r; return; }  // prima riga del messaggio
    if (inizia(r, "+CMTI:")) { auto f = campiAt(r.substr(6)); if (f.size() >= 2) segnaDaLeggere(atoi(f[1].c_str())); return; }
    if (inizia(r, "+CGNSSPWR: READY")) { gpsPronto_ = true; return; }
    if (op_ == O_NIENTE) return;
    if (r == "OK") { fine(true); return; }
    if (r == "ERROR" || inizia(r, "+CME ERROR") || inizia(r, "+CMS ERROR")) { fine(false); return; }
    switch (op_) {
      case O_INIZIO: if (inizia(r, "+CPIN:")) simOk_ = r.find("READY") != std::string::npos; break;
      case O_LEGGI:
        if (!corpo_ && inizia(r, "+CMGR:")) {
          auto f = campiAt(r.substr(6));
          corpo_ = true;
          if (f.size() >= 4) { sms_.numero = normalizzaNumero(f[1]); sms_.utc = utcDaRete(f[3]); }
        }
        break;
      case O_ELENCO: if (inizia(r, "+CMGL:")) segnaDaLeggere(atoi(r.c_str() + 6)); break;
      case O_RETE:
        if (inizia(r, "+CREG:") || inizia(r, "+CEREG:")) {
          auto f = campiAt(r.substr(r.find(':') + 1));
          int s = f.size() >= 2 ? atoi(f[1].c_str()) : 0;
          bool ok = s == 1 || s == 5 || s == 6 || s == 7;
          if (inizia(r, "+CREG:")) creg_ = ok; else cereg_ = ok;
        }
        break;
      case O_SEGNALE: if (inizia(r, "+CSQ:")) csq_ = atoi(r.c_str() + 5); break;
      case O_ORA:
        if (inizia(r, "+CCLK:")) {
          auto f = campiAt(r.substr(6));
          std::string v = f[0];
          while (!v.empty() && v[0] == ' ') v.erase(0, 1);
          int64_t u = utcDaRete(v);
          if (u) { utc_ = u; oraOk_ = true; }
        }
        break;
      case O_GPS_INFO:
        if (inizia(r, "+CGPSINFO:")) {
          Posizione p = leggiGpsInfo(r);
          if (p.valida) { pos_ = p; posNuova_ = true; if (p.utc) { utc_ = p.utc; oraOk_ = true; } }
        }
        break;
      default: break;
    }
  }

  Fase fase_ = SPENTO;
  Op op_ = O_NIENTE;
  std::string riga_;
  std::deque<Uscente> coda_;
  std::deque<int> daLeggere_, daCancellare_;
  std::deque<SmsRicevuto> ricevuti_;
  SmsRicevuto sms_, ultimo_;
  Posizione pos_;
  int64_t utc_ = 0;
  ms_t ora_ = 0, inizioFase_ = 0, prossimo_ = 0, scade_ = 0, gpsDa_ = 0, senzaReteDa_ = 0;
  ms_t tRete_ = 0, tSegnale_ = 0, tOra_ = 0, tElenco_ = 0, tGps_ = 0, tGpsCambio_ = 0;
  int passo_ = 0, tentPasso_ = 0, scaduti_ = 0, falliti_ = 0, csq_ = 99;
  uint32_t riavvii_ = 0;
  bool simOk_ = false, creg_ = false, cereg_ = false, gps_ = false, gpsPronto_ = false, corpo_ = false, turno_ = false;
  bool posNuova_ = false, fallito_ = false, riavviato_ = false, oraOk_ = false;
};
