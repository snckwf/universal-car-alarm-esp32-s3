// centrale.h - Macchina a stati dell'antifurto: zone, sirena, frecce, LED e blocco motore.
// File senza dipendenze da Arduino: si prova anche sul PC (cartella test_pc).
#pragma once
#include "configurazione.h"
#include <vector>

enum Stato : uint8_t { DISINSERITO, USCITA, INSERITO, INGRESSO, ALLARME };

enum Causa : uint8_t {  // 0-5 = zone
  C_QUADRO = 6, C_INCLINAZIONE, C_VIBRAZIONE, C_GPS, C_BATTERIA, C_ALIMENTAZIONE, N_CAUSE, C_NESSUNA = 255
};

enum Fonte : uint8_t { F_SISTEMA, F_TELECOMANDO, F_WEB, F_SMS, F_PULSANTE, F_AUTOMATICO };

enum TipoEvento : uint8_t {
  E_AVVIO, E_INSERITO, E_SORVEGLIA, E_DISINSERITO, E_ALLARME, E_FINE_ALLARME, E_ANNULLATO, E_RIFIUTATO,
  E_ZONA_ESCLUSA, E_ZONA_RIAMMESSA, E_BLOCCO_ATTESA, E_BLOCCO_ON, E_BLOCCO_OFF, E_BLOCCO_SOSPESO, E_SIRENA_FERMATA,
  E_OFFICINA_ON, E_OFFICINA_OFF, E_12V_ASSENTE, E_BATT_BASSA, E_TAMPONE_BASSA, E_BATT_RIPRISTINO,
  E_PASS_ERRATA, E_PASS_BLOCCATA, E_CONFIG, E_MODEM_RIAVVIO, E_SMS_FALLITO, E_SMS_IGNOTO, E_AP_SPENTO, E_AP_ACCESO, E_PROVA,
  E_PRIMO_ACCESSO, E_PASS_CAMBIATA, E_PASS_RECUPERATA, E_CODICE_SMS, E_RECUPERO_AUTO,
  N_EVENTI
};

struct Evento { TipoEvento tipo; uint8_t causa; Fonte fonte; };

enum Esito : uint8_t { FATTO, GIA, RIF_QUADRO, RIF_OFFICINA, RIF_STATO, IN_ATTESA, RIF_DISATTIVO };

constexpr ms_t STABILITA_ZONA = 3000;       // plafoniera temporizzata: porta chiusa da almeno 3 s
constexpr ms_t SIRENA_MASSIMA = 170000;     // sempre sotto i 180 s dell'art. 350 reg. CdS
constexpr ms_t QUIETE_EVENTO = 60000;       // allarmi piu' vicini di cosi' fanno parte dello stesso evento
constexpr ms_t PROVA_BLOCCO = 5000;
constexpr ms_t RECUPERO_PRESSIONE = 10000;  // pulsante nascosto tenuto premuto per scegliere una nuova password
constexpr ms_t RECUPERO_DURATA = 300000;

struct Ingressi {
  bool aMassa[N_ZONE] = {};   // contatto della zona chiuso verso massa
  bool telecomando = false, nascosto = false, quadro = false;
  bool v12 = true;            // 12 V dell'auto presente
  int minuti = -1;            // ora locale in minuti, -1 se non valida
};

struct Uscite { bool sirena = false, frecce = false, blocco = false, led = false; };

// Stato da ritrovare dopo un riavvio
struct Salvato {
  uint8_t stato = DISINSERITO;
  uint8_t memoria = 0, attesa = 0, sospeso = 0, traghetto = 0, officina = 0, frecceAccese = 0;
  uint8_t conteggi[N_CAUSE] = {};
};

class Filtro {  // antirimbalzo
 public:
  void avvia(bool v, ms_t t) { stab_ = grezzo_ = v; da_ = t; }
  bool aggiorna(bool v, ms_t t, ms_t durata) {
    if (v != grezzo_) { grezzo_ = v; da_ = t; }
    if (grezzo_ != stab_ && t - da_ >= durata) { stab_ = grezzo_; return true; }
    return false;
  }
  bool valore() const { return stab_; }
  bool grezzo() const { return grezzo_; }
  bool stabile(bool v, ms_t t, ms_t durata) const { return stab_ == v && grezzo_ == v && t - da_ >= durata; }
 private:
  bool stab_ = false, grezzo_ = false;
  ms_t da_ = 0;
};

class Frecce {
 public:
  bool accese = false;  // stato presunto delle quattro frecce (modo impulso)
  void continuo(bool on) { continuo_ = on; }
  void lampeggi(int n, ms_t t, ms_t pausa, int32_t periodo) { da_ = t + pausa; fino_ = da_ + (ms_t)n * periodo; }
  void ferma() { continuo_ = false; da_ = fino_ = 0; }
  bool rele(const Config &c, bool v12, ms_t t) {
    bool vuole = continuo_ || (t >= da_ && t < fino_);
    if (!v12) { accese = false; impulsoFino_ = 0; pausaFino_ = 0; return false; }  // senza 12 V le frecce sono spente
    if (c[K_FR_MODO] == FRECCE_MANTENUTO) { accese = vuole; return vuole; }
    if (t < impulsoFino_) return true;
    if (vuole != accese && t >= pausaFino_) {
      accese = vuole;
      impulsoFino_ = t + c[K_FR_IMPULSO];
      pausaFino_ = impulsoFino_ + 250;  // il pulsante deve risultare rilasciato tra un impulso e l'altro
      return true;
    }
    return false;
  }
  bool attive(ms_t t) const { return continuo_ || (t >= da_ && t < fino_); }
 private:
  bool continuo_ = false;
  ms_t da_ = 0, fino_ = 0, impulsoFino_ = 0, pausaFino_ = 0;
};

class Squillo {
 public:
  void suona(int n, ms_t on, ms_t off, ms_t t) { n_ = n; on_ = on; per_ = on + off; da_ = t; }
  void ferma() { n_ = 0; }
  bool uscita(ms_t t) {
    if (!n_) return false;
    if (t < da_) return false;
    ms_t d = t - da_;
    if (d >= per_ * n_) { n_ = 0; return false; }
    return d % per_ < on_;
  }
 private:
  int n_ = 0;
  ms_t on_ = 0, per_ = 1, da_ = 0;
};

class Centrale {
 public:
  explicit Centrale(const Config &c) : c(c) {}

  // --- lettura dello stato
  Stato stato() const { return stato_; }
  bool armato() const { return stato_ >= INSERITO; }
  bool zonaAperta(int z) const { return aperta(z); }
  bool zonaSorvegliata(int z) const { return armato() && sorvegliata_[z]; }
  bool zonaInAllarme(int z) const { return stato_ == ALLARME && inAllarme_[z]; }
  bool quadro() const { return quadro_.valore() || quadro_.grezzo(); }
  bool memoria() const { return memoria_; }
  bool attesa() const { return attesa_; }
  bool sospeso() const { return sospeso_; }
  bool traghetto() const { return traghetto_; }
  bool officina() const { return officina_; }
  bool provaBlocco() const { return provaBlocco_; }
  bool sirenaInCorso() const { return stato_ == ALLARME && !muta_ && usata_ < SIRENA_MASSIMA; }
  bool frecceAttive() const { return frecce_.attive(ora_); }
  uint32_t telecomandi() const { return telecomandi_; }
  bool ascoltaTelecomando() const { return ora_ < ascoltaFino_; }
  int restano() const {  // secondi rimasti di uscita o ingresso
    ms_t d = stato_ == USCITA ? c[K_USCITA] : stato_ == INGRESSO ? c[K_INGRESSO] : 0;
    ms_t p = ora_ - inizio_;
    d *= 1000;
    return d > p ? (int)((d - p + 999) / 1000) : 0;
  }
  // Password dimenticata, senza SMS: vale solo da disinserito e a quadro acceso
  bool recuperoAuto() const { return recuperoFino_ && ora_ < recuperoFino_ && stato_ == DISINSERITO && quadro(); }
  int recuperoResta() const { return recuperoAuto() ? (int)((recuperoFino_ - ora_ + 999) / 1000) : 0; }
  void chiudiRecupero() { recuperoFino_ = 0; }
  void impostaConfigurata(bool v) { configurata_ = v; }  // false = primo accesso da fare: lo segnala il LED
  const Uscite &uscite() const { return u_; }
  bool prossimo(Evento &e) {
    if (eventi_.empty()) return false;
    e = eventi_.front();
    eventi_.erase(eventi_.begin());
    return true;
  }

  Salvato daSalvare() const {
    Salvato s;
    s.stato = stato_ == INGRESSO || stato_ == ALLARME ? (uint8_t)INSERITO : (uint8_t)stato_;
    s.memoria = memoria_; s.attesa = attesa_; s.sospeso = sospeso_; s.traghetto = traghetto_; s.officina = officina_;
    s.frecceAccese = c[K_FR_MODO] == FRECCE_IMPULSO && stato_ == ALLARME && frecce_.accese;
    memcpy(s.conteggi, conteggi_, sizeof conteggi_);
    return s;
  }

  // Primo passo dopo l'accensione. tensioneTornata: riavvio per mancanza totale di alimentazione.
  void avvia(const Salvato &s, const Ingressi &in, ms_t t, bool tensioneTornata) {
    ora_ = t; in_ = in;
    for (int i = 0; i < N_ZONE; i++) zona_[i].avvia(in.aMassa[i], t);
    quadro_.avvia(in.quadro, t); quadroVisto_ = t; tele_.avvia(in.telecomando, t); nascosto_.avvia(in.nascosto, t);
    radioDa_ = t + 3000;
    condAuto_ = t;
    officina_ = s.officina;
    if (officina_) return;
    attesa_ = s.attesa; memoria_ = s.memoria;
    if (s.stato == USCITA) { stato_ = USCITA; inizio_ = t; traghetto_ = s.traghetto; return; }
    if (s.stato != INSERITO) { if (!tensioneTornata) frecce_.accese = s.frecceAccese; return; }
    memcpy(conteggi_, s.conteggi, sizeof conteggi_);
    sospeso_ = s.sospeso; traghetto_ = s.traghetto;
    frecce_.accese = s.frecceAccese && !tensioneTornata;
    stato_ = INSERITO;
    quadroSorv_ = true;
    // Le zone tornano sorvegliate solo dopo 3 s da chiuse. Se il riavvio e' avvenuto durante un allarme
    // il tempo di sirena gia' usato non e' noto: si riparte solo dopo la quiete.
    if (!tensioneTornata && memoria_) { usata_ = SIRENA_MASSIMA; fine_ = t; } else fine_ = 0, usata_ = 0;
    if (tensioneTornata) scatta(C_ALIMENTAZIONE);
  }

  void aggiorna(const Ingressi &in, ms_t t) {
    ms_t dt = t - ora_;
    ora_ = t;
    bool tornata = in.v12 && !in_.v12;
    in_ = in;
    if (tornata || !in.v12) radioDa_ = t + 3000;  // il ricevitore che si riaccende non deve contare come una pressione

    for (int i = 0; i < N_ZONE; i++) zona_[i].aggiorna(in.aMassa[i], t, 60);
    quadro_.aggiorna(in.quadro, t, 50);
    if (quadro()) quadroVisto_ = t;
    if (tornata && armato()) scatta(C_ALIMENTAZIONE);

    if (!c[K_RADIO]) {  // optional non montato: ingresso ignorato. Il filtro segue il livello, cosi' attivandolo a contatto chiuso non parte niente
      tele_.avvia(in.telecomando, t);
      radioDa_ = t + 3000;
      ascoltaFino_ = 0;
    } else if (tele_.aggiorna(in.telecomando, t, 50) && tele_.valore() && t >= radioDa_) {
      telecomandi_++;
      if (t < ascoltaFino_) ascoltaFino_ = 0;  // prova: la pressione viene solo contata
      else if (stato_ == DISINSERITO) inserisci(F_TELECOMANDO);
      else disinserisci(F_TELECOMANDO);
    }
    // Recupero della password: la pressione deve cominciare e finire da disinserito con il quadro acceso.
    // Se era inserito la stessa pressione disinserisce soltanto: bisogna rilasciare e ripremere.
    bool premuto = nascosto_.aggiorna(in.nascosto, t, 50) && nascosto_.valore();
    bool adatto = configurata_ && stato_ == DISINSERITO && quadro() && !attesa_;
    if (premuto) recuperoPremuto_ = adatto;
    if (!adatto || !nascosto_.valore()) recuperoPremuto_ = false;
    if (recuperoPremuto_ && nascosto_.stabile(true, t, RECUPERO_PRESSIONE)) {
      recuperoPremuto_ = false;
      recuperoFino_ = t + RECUPERO_DURATA;
      evento(E_RECUPERO_AUTO, C_NESSUNA, F_PULSANTE);
    }
    if (recuperoFino_ && !recuperoAuto()) recuperoFino_ = 0;
    bool tenuto = nascosto_.stabile(true, t, 1000);
    if (tenuto && !nascostoUsato_) { nascostoUsato_ = true; disinserisci(F_PULSANTE); }
    if (!nascosto_.valore()) nascostoUsato_ = false;

    if (attesa_ && !armato() && t - quadroVisto_ >= 2000) inserisciDiretto(F_SMS);

    switch (stato_) {
      case DISINSERITO: automatismi(); break;
      case USCITA:
        if (quadro()) {  // chi e' al volante non deve trovarsi l'antifurto inserito
          stato_ = DISINSERITO; traghetto_ = false; viaggio_ = false;
          squilloLungo(); evento(E_ANNULLATO, C_QUADRO, F_SISTEMA);
        } else if (t - inizio_ >= (ms_t)c[K_USCITA] * 1000) sorveglia();
        break;
      case ALLARME:
        if (in.v12 && !muta_ && usata_ < SIRENA_MASSIMA) usata_ += dt;
        controlla();
        if (t - inizio_ >= (ms_t)c[K_SIRENA] * 1000) {
          stato_ = INSERITO; fine_ = t; allarmePorta_ = false; muta_ = false;
          memset(inAllarme_, 0, sizeof inAllarme_);
          frecce_.continuo(false);
          evento(E_FINE_ALLARME, C_NESSUNA, F_SISTEMA);
        }
        break;
      case INGRESSO:
        controlla();
        if (stato_ == INGRESSO && t - inizio_ >= (ms_t)c[K_INGRESSO] * 1000) scatta(causaIngresso_);
        break;
      case INSERITO: controlla(); break;
    }
    calcolaUscite();
  }

  // --- comandi
  Esito inserisci(Fonte f, bool traghetto = false) {
    if (officina_) { squilloLungo(); evento(E_RIFIUTATO, C_NESSUNA, f); return RIF_OFFICINA; }
    if (stato_ != DISINSERITO) return GIA;
    if (quadro()) { squilloLungo(); evento(E_RIFIUTATO, C_QUADRO, f); return RIF_QUADRO; }
    prepara(traghetto);
    stato_ = USCITA;
    if (squilliAttivi()) squillo_.suona(1, 120, 250, ora_);
    frecce_.lampeggi(c[K_FR_INS], ora_, 0, c[K_FR_PERIODO]);
    evento(E_INSERITO, C_NESSUNA, f);
    return FATTO;
  }

  Esito disinserisci(Fonte f) {
    bool eraAttesa = attesa_;
    if (f != F_TELECOMANDO) attesa_ = false;
    if (stato_ == DISINSERITO) return eraAttesa && !attesa_ ? FATTO : GIA;
    bool allarmato = memoria_, inAllarme = stato_ == ALLARME;
    ms_t pausa = inAllarme ? 1000 : 0;  // stacca squilli e lampeggi di conferma da quelli dell'allarme
    spegniTutto();
    if (squilliAttivi()) squillo_.suona(allarmato ? 4 : 2, 120, 250, ora_ + pausa);
    frecce_.lampeggi(c[K_FR_DIS], ora_, pausa, c[K_FR_PERIODO]);
    reinserisci_ = c[K_REINS] > 0 && f != F_PULSANTE;
    reinserisciDa_ = ora_;
    evento(E_DISINSERITO, C_NESSUNA, f);
    return FATTO;
  }

  Esito blocca(Fonte f) {
    if (officina_) return RIF_OFFICINA;
    if (!c[K_BLOCCO]) return RIF_DISATTIVO;
    if (armato()) { sospeso_ = false; return GIA; }
    if (quadro()) { attesa_ = true; evento(E_BLOCCO_ATTESA, C_QUADRO, f); return IN_ATTESA; }
    inserisciDiretto(f);
    return FATTO;
  }

  Esito sblocca(Fonte f) {  // rilascia il motore, l'allarme resta com'e'
    if (!attesa_ && (sospeso_ || !armato())) return GIA;
    attesa_ = false;
    if (armato()) sospeso_ = true;
    evento(E_BLOCCO_SOSPESO, C_NESSUNA, f);
    calcolaUscite();
    return FATTO;
  }

  Esito fermaSirena(Fonte f) {
    if (stato_ != ALLARME || muta_) return GIA;
    muta_ = true;
    evento(E_SIRENA_FERMATA, C_NESSUNA, f);
    calcolaUscite();
    return FATTO;
  }

  void impostaOfficina(bool on, Fonte f) {
    if (on == officina_) return;
    if (on) { spegniTutto(); attesa_ = false; provaBlocco_ = false; memoria_ = false; reinserisci_ = false; }
    officina_ = on;
    viaggio_ = false;
    evento(on ? E_OFFICINA_ON : E_OFFICINA_OFF, C_NESSUNA, f);
    calcolaUscite();
  }

  Esito trovami() {
    if (stato_ == ALLARME || stato_ == INGRESSO) return RIF_STATO;
    squillo_.suona(1, 120, 250, ora_);
    frecce_.lampeggi(1, ora_, 0, c[K_FR_PERIODO]);
    return FATTO;
  }

  // Prove, solo da disinserito
  Esito provaSirena() { if (stato_ != DISINSERITO) return RIF_STATO; squillo_.suona(1, 200, 250, ora_); return FATTO; }
  Esito provaFrecce() { if (stato_ != DISINSERITO) return RIF_STATO; frecce_.lampeggi(3, ora_, 0, c[K_FR_PERIODO]); return FATTO; }
  Esito provaLed() { if (stato_ != DISINSERITO) return RIF_STATO; ledFino_ = ora_ + 3000; return FATTO; }
  Esito provaTelecomando() { if (!c[K_RADIO]) return RIF_DISATTIVO; if (stato_ != DISINSERITO) return RIF_STATO; ascoltaFino_ = ora_ + 30000; return FATTO; }
  Esito provaBloccoMotore() {
    if (stato_ != DISINSERITO) return RIF_STATO;
    if (officina_) return RIF_OFFICINA;
    if (quadro()) return RIF_QUADRO;
    provaBlocco_ = true; provaBloccoDa_ = ora_;
    return FATTO;
  }

  void batteriaAssente() { if (armato()) scatta(C_BATTERIA); }
  void movimento(Causa causa) { if (armato() && !traghetto_) scatta(causa); }

  bool notte() const {
    if (!c[K_NOTTE] || in_.minuti < 0) return false;  // senza ora valida il silenzioso non si applica
    int da = c[K_NOTTE_DA], a = c[K_NOTTE_A], m = in_.minuti;
    return da <= a ? (m >= da && m < a) : (m >= da || m < a);
  }

 private:
  bool aperta(int z) const { return zona_[z].valore() != (bool)c[K_ZNC + z]; }
  bool chiusaStabile(int z) const { return zona_[z].stabile(c[K_ZNC + z], ora_, STABILITA_ZONA); }
  bool squilliAttivi() const { return c[K_SQUILLI] && !notte(); }
  void squilloLungo() { if (squilliAttivi()) squillo_.suona(1, 1000, 250, ora_); }
  void evento(TipoEvento e, uint8_t causa, Fonte f) { if (eventi_.size() < 40) eventi_.push_back({e, causa, f}); }

  void prepara(bool traghetto) {
    memset(conteggi_, 0, sizeof conteggi_);
    memset(inAllarme_, 0, sizeof inAllarme_);
    memoria_ = sospeso_ = muta_ = allarmePorta_ = provaBlocco_ = reinserisci_ = viaggio_ = false;
    usata_ = 0; fine_ = 0;
    traghetto_ = traghetto;
    inizio_ = ora_;
    ascoltaFino_ = 0; ledFino_ = 0;
  }

  void inserisciDiretto(Fonte f) {  // BLOCCA: niente tempo di uscita
    prepara(false);
    evento(E_INSERITO, C_NESSUNA, f);
    sorveglia();
  }

  void sorveglia() {
    stato_ = INSERITO; attesa_ = false; quadroSorv_ = true;
    bool qualcunaAperta = false;
    for (int i = 0; i < N_ZONE; i++) {
      sorvegliata_[i] = c.zonaUsata(i) && chiusaStabile(i);
      segnalata_[i] = c.zonaUsata(i) && aperta(i);
      if (segnalata_[i]) { qualcunaAperta = true; evento(E_ZONA_ESCLUSA, i, F_SISTEMA); }
    }
    if (qualcunaAperta) squilloLungo();
    evento(E_SORVEGLIA, C_NESSUNA, F_SISTEMA);
  }

  void controlla() {
    for (int i = 0; i < N_ZONE; i++) {
      if (!c.zonaUsata(i)) { sorvegliata_[i] = false; continue; }
      if (!sorvegliata_[i]) {
        if (chiusaStabile(i)) {
          sorvegliata_[i] = true;
          if (segnalata_[i]) { segnalata_[i] = false; evento(E_ZONA_RIAMMESSA, i, F_SISTEMA); }
        }
      } else if (aperta(i)) {
        if (c[K_ZRIT + i] && stato_ == INSERITO && conteggi_[i] < c[K_MAXALL]) {
          sorvegliata_[i] = false;
          stato_ = INGRESSO; inizio_ = ora_; causaIngresso_ = (Causa)i;
        } else if (c[K_ZRIT + i] && stato_ == INGRESSO) {
          sorvegliata_[i] = false;  // gia' dentro il tempo di ingresso
        } else {
          sorvegliata_[i] = false;
          scatta((Causa)i);
        }
      }
    }
    if (quadroSorv_ && quadroPerBlocco()) { quadroSorv_ = false; scatta(C_QUADRO); }
    else if (!quadroSorv_ && ora_ - quadroVisto_ >= 1000) quadroSorv_ = true;
  }

  // Con il pulsante start quadro e avviamento arrivano quasi insieme: nessun antirimbalzo.
  bool quadroPerBlocco() const { return c[K_VARIANTE] == AVV_START ? quadro() : quadro_.valore(); }

  void scatta(Causa causa) {
    if (!armato() || conteggi_[causa] >= c[K_MAXALL]) {
      if (stato_ == INGRESSO && causa == causaIngresso_) stato_ = INSERITO;
      return;
    }
    conteggi_[causa]++;
    memoria_ = true;
    if (stato_ != ALLARME) {
      if (fine_ == 0 || ora_ - fine_ >= QUIETE_EVENTO) usata_ = 0;
      stato_ = ALLARME; inizio_ = ora_; muta_ = false;
    } else if (causa == C_ALIMENTAZIONE) inizio_ = ora_;  // la 12 V e' tornata: adesso la sirena puo' suonare
    if (causa < N_ZONE) {
      inAllarme_[causa] = true;
      allarmePorta_ = allarmePorta_ || causa < 4;
    }
    squillo_.ferma();
    if (c[K_FR_ALL]) frecce_.continuo(true);
    evento(E_ALLARME, causa, F_SISTEMA);
  }

  void spegniTutto() {
    stato_ = DISINSERITO;
    muta_ = allarmePorta_ = sospeso_ = traghetto_ = viaggio_ = false;
    memset(inAllarme_, 0, sizeof inAllarme_);
    memset(sorvegliata_, 0, sizeof sorvegliata_);
    condAuto_ = ora_;
    squillo_.ferma(); frecce_.ferma();
    calcolaUscite();
  }

  void automatismi() {
    bool chiuse = true;
    for (int i = 0; i < N_ZONE; i++) if (c.zonaUsata(i) && !chiusaStabile(i)) chiuse = false;
    bool q = quadro();
    if (q) viaggio_ = true;
    if (q || !chiuse) condAuto_ = ora_;
    if (officina_ || attesa_) return;
    if (reinserisci_) {
      bool apertaOra = false;
      for (int i = 0; i < N_ZONE; i++) if (c.zonaUsata(i) && aperta(i)) apertaOra = true;
      if (q || apertaOra) reinserisci_ = false;
      else if (chiuse && ora_ - reinserisciDa_ >= (ms_t)c[K_REINS] * 60000) { inserisci(F_AUTOMATICO); return; }
    }
    if (c[K_AUTO_INS] && viaggio_ && ora_ - condAuto_ >= (ms_t)c[K_AUTO_INS] * 60000) inserisci(F_AUTOMATICO);
  }

  void calcolaUscite() {
    ms_t t = ora_;
    // Il blocco motore e' ricalcolato da zero a ogni giro: nessuna memoria che possa restare attiva.
    bool blocco = armato() && c[K_BLOCCO] && !sospeso_ && !officina_ &&
                  (quadroPerBlocco() || (c[K_BLOCCO_PORTA] && allarmePorta_ && in_.v12));  // senza 12 V la bobina non ha alimentazione: non si spreca la tampone
    if (provaBlocco_ && (stato_ != DISINSERITO || quadro() || officina_ || t - provaBloccoDa_ >= PROVA_BLOCCO)) provaBlocco_ = false;
    blocco = blocco || provaBlocco_;
    if (blocco != u_.blocco) evento(blocco ? E_BLOCCO_ON : E_BLOCCO_OFF, provaBlocco_ ? (uint8_t)C_NESSUNA : (uint8_t)C_QUADRO, F_SISTEMA);
    u_.blocco = blocco;

    bool suona = squillo_.uscita(t);
    if (stato_ == ALLARME) suona = !muta_ && usata_ < SIRENA_MASSIMA && (t - inizio_) % 5000 < 4000;  // 4 s si', 1 s no
    u_.sirena = suona && in_.v12;
    u_.frecce = frecce_.rele(c, in_.v12, t);

    bool led = false;
    switch (stato_) {
      case DISINSERITO:
        if (t < ledFino_) led = true;
        else if (recuperoAuto()) led = t % 200 < 100;                                    // si puo' scegliere la nuova password
        else if (!configurata_) led = t % 2000 < 100 || (t % 2000 >= 250 && t % 2000 < 350);  // due lampi: primo accesso da fare
        break;
      case USCITA: led = (t - inizio_) % 1000 < 500; break;
      case INSERITO: led = (memoria_ || !in_.v12) ? t % 300 < 100 : t % 2000 < 60; break;
      default: led = t % 300 < 100;
    }
    u_.led = led;
  }

  const Config &c;
  Stato stato_ = DISINSERITO;
  Ingressi in_;
  Uscite u_;
  Filtro zona_[N_ZONE], quadro_, tele_, nascosto_;
  Frecce frecce_;
  Squillo squillo_;
  std::vector<Evento> eventi_;
  ms_t ora_ = 0, inizio_ = 0, fine_ = 0, usata_ = 0, quadroVisto_ = 0, radioDa_ = 0, condAuto_ = 0;
  ms_t reinserisciDa_ = 0, provaBloccoDa_ = 0, ledFino_ = 0, ascoltaFino_ = 0, recuperoFino_ = 0;
  bool configurata_ = true, recuperoPremuto_ = false;
  bool sorvegliata_[N_ZONE] = {}, segnalata_[N_ZONE] = {}, inAllarme_[N_ZONE] = {};
  uint8_t conteggi_[N_CAUSE] = {};
  uint32_t telecomandi_ = 0;
  Causa causaIngresso_ = C_NESSUNA;
  bool memoria_ = false, muta_ = false, allarmePorta_ = false, quadroSorv_ = false, sospeso_ = false, attesa_ = false;
  bool traghetto_ = false, officina_ = false, provaBlocco_ = false, viaggio_ = false, reinserisci_ = false, nascostoUsato_ = false;
};
