// accesso.h - Password di 6 cifre della pagina web e degli SMS: regole, tentativi, sessioni, recupero via SMS.
// File senza dipendenze da Arduino: si prova anche sul PC (cartella test_pc). Il calcolo PBKDF2 sta nello sketch.
#pragma once
#include "configurazione.h"
#include <string>

constexpr int N_SESSIONI = 3;                 // telefoni collegati insieme
constexpr ms_t SESSIONE_INATTIVA = 600000;    // 10 minuti senza toccare la pagina
constexpr ms_t CODICE_DURATA = 600000;        // validita' del codice temporaneo mandato via SMS
constexpr int CODICI_AL_GIORNO = 3;
constexpr int ERRORI_MASSIMI = 5;

// Quello che resta in memoria al posto della password
struct Credenziale { uint8_t sale[16]; uint8_t impronta[32]; uint32_t iterazioni; };

// Il tempo del confronto non dipende da quanti caratteri sono giusti.
inline bool ugualiCostante(const uint8_t *a, const uint8_t *b, size_t n) {
  volatile uint8_t d = 0;
  for (size_t i = 0; i < n; i++) d = d | (uint8_t)(a[i] ^ b[i]);
  return d == 0;
}
inline bool ugualiCostante(const std::string &a, const std::string &b) {
  return a.size() == b.size() && ugualiCostante((const uint8_t *)a.data(), (const uint8_t *)b.data(), a.size());
}

inline bool seiCifre(const std::string &p) {
  if (p.size() != 6) return false;
  for (char ch : p) if (ch < '0' || ch > '9') return false;
  return true;
}

// 111111, 123456, 654321, 135791, 121212, 123123, 112233: i primi che uno prova.
inline bool banale(const std::string &p) {
  if (!seiCifre(p)) return true;
  auto passo = [&](int da, int a) { return (p[a] - p[da] + 10) % 10; };
  bool scala = true, coppie = p[0] == p[1] && p[2] == p[3] && p[4] == p[5] && passo(0, 2) == passo(2, 4);
  for (int i = 1; i < 5; i++) scala = scala && passo(i, i + 1) == passo(0, 1);
  return scala || coppie || p.substr(0, 3) == p.substr(3) || (p.substr(0, 2) == p.substr(2, 2) && p.substr(2, 2) == p.substr(4));
}

// ---------------------------------------------------------------- tentativi, comuni a pagina web e SMS
struct StatoGuardia { uint8_t errori = 0, livello = 0, bloccata = 0, libero = 0; };

class Guardia {  // cinque errori = 5 minuti di blocco, poi 15, poi 60
 public:
  enum Risposta { GIUSTO, SBAGLIATO, BLOCCATO };
  // Un riavvio non accorcia il blocco: riparte intero.
  void avvia(const StatoGuardia &s, ms_t t) {
    s_ = s;
    if (s_.livello > 3) s_.livello = 3;
    if (s_.bloccata) fino_ = t + durata();
    else if (s_.errori >= ERRORI_MASSIMI) blocca(t);  // corrente tolta durante il quinto controllo
  }
  // true = il blocco e' appena finito, lo stato va salvato
  bool aggiorna(ms_t t) {
    if (!s_.bloccata || t < fino_) return false;
    s_.bloccata = s_.errori = 0;
    return true;
  }
  // Il tentativo si conta (e si salva) prima di controllarlo: togliere corrente non regala prove.
  bool prenota(ms_t t) {
    aggiorna(t);
    if (s_.bloccata) return false;
    s_.errori++;
    return true;
  }
  Risposta esito(bool giusto, ms_t t) {
    if (giusto) { azzera(); return GIUSTO; }
    if (s_.errori >= ERRORI_MASSIMI) { blocca(t); return BLOCCATO; }
    return SBAGLIATO;
  }
  void azzera() { s_ = StatoGuardia(); fino_ = 0; }
  bool bloccata(ms_t t) const { return s_.bloccata && t < fino_; }
  int restano(ms_t t) const { return bloccata(t) ? (int)((fino_ - t + 999) / 1000) : 0; }  // secondi
  int rimasti() const { return ERRORI_MASSIMI - s_.errori; }
  int minutiBlocco() const { return (int)(durata() / 60000); }
  StatoGuardia stato() const { return s_; }
 private:
  ms_t durata() const { return s_.livello <= 1 ? 300000 : s_.livello == 2 ? 900000 : 3600000; }
  void blocca(ms_t t) { if (s_.livello < 3) s_.livello++; s_.bloccata = 1; fino_ = t + durata(); }
  StatoGuardia s_;
  ms_t fino_ = 0;
};

// ---------------------------------------------------------------- sessioni: solo in RAM, un riavvio le chiude
class Sessioni {
 public:
  void apri(const std::string &token, ms_t t) {
    int k = 0;
    for (int i = 0; i < N_SESSIONI; i++) {
      if (v_[i].token.empty()) { k = i; break; }
      if (v_[i].uso < v_[k].uso) k = i;
    }
    v_[k] = {token, t};
  }
  // rinnova = c'e' stata un'azione della persona; l'aggiornamento automatico della pagina non conta
  bool valida(const std::string &token, ms_t t, bool rinnova) {
    bool ok = false;
    for (Una &s : v_) {
      if (!s.token.empty() && t - s.uso >= SESSIONE_INATTIVA) s = Una();
      if (token.empty() || s.token.empty() || !ugualiCostante(token, s.token)) continue;
      ok = true;
      if (rinnova) s.uso = t;
    }
    return ok;
  }
  void chiudi(const std::string &token) { for (Una &s : v_) if (!token.empty() && ugualiCostante(token, s.token)) s = Una(); }
  void chiudiTutte() { for (Una &s : v_) s = Una(); }
 private:
  struct Una { std::string token; ms_t uso = 0; };
  Una v_[N_SESSIONI];
};

// ---------------------------------------------------------------- password dimenticata: codice temporaneo via SMS
struct StatoRecupero { int64_t inizioUtc = 0; int64_t richieste = 0; };

class RecuperoSms {
 public:
  void avvia(const StatoRecupero &s, ms_t t) { s_ = s; giornoDa_ = t; }
  bool puoChiedere(ms_t t, int64_t utc) {
    if ((utc && s_.inizioUtc && utc - s_.inizioUtc >= 86400) || t - giornoDa_ >= 86400000) s_ = StatoRecupero();
    return s_.richieste < CODICI_AL_GIORNO;
  }
  void nuovo(const std::string &codice, ms_t t, int64_t utc) {
    if (!s_.richieste) { s_.inizioUtc = utc; giornoDa_ = t; }
    s_.richieste++;
    codice_ = codice; fino_ = t + CODICE_DURATA;
  }
  bool attivo(ms_t t) const { return !codice_.empty() && t < fino_; }
  bool usa(const std::string &dato, ms_t t) {  // vale una volta sola
    if (!attivo(t) || !ugualiCostante(dato, codice_)) return false;
    annulla();
    return true;
  }
  void annulla() { codice_.clear(); fino_ = 0; }
  StatoRecupero stato() const { return s_; }
 private:
  StatoRecupero s_;
  std::string codice_;  // solo in RAM
  ms_t fino_ = 0, giornoDa_ = 0;
};
