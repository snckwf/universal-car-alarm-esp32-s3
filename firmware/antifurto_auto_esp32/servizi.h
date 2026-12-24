// servizi.h - Batterie, auto spostata, tentativi del PIN, lettura di SMS, coordinate e ora.
// File senza dipendenze da Arduino: si prova anche sul PC (cartella test_pc).
#pragma once
#include "configurazione.h"
#include <math.h>
#include <stdio.h>
#include <string>
#include <vector>

// ---------------------------------------------------------------- batterie
enum EventoBatteria : uint8_t { EB_ASSENTE = 1, EB_BASSA = 2, EB_TAMPONE = 4, EB_RIPRISTINO = 8 };

class Batterie {
 public:
  explicit Batterie(const Config &c) : c(c) {}
  // Tensioni in millivolt. Restituisce gli eventi scattati in questo giro.
  uint8_t aggiorna(int32_t vAuto, int32_t vTamp, ms_t t) {
    uint8_t ev = 0;
    if (!presente_) {
      if (da(0, vAuto > c[K_V_ASSENTE] + 1000, t, 500)) presente_ = true;
      da(1, false, t, 0);
    } else if (da(1, vAuto < c[K_V_ASSENTE], t, 3000)) {
      presente_ = false;
      nuovaAssenza_ = true;
      da(0, false, t, 0);
      if (!segnAssente_) { segnAssente_ = true; ev |= EB_ASSENTE; }
    }
    if (da(2, presente_ && vAuto < c[K_V_BASSA], t, 600000) && !segnBassa_) { segnBassa_ = true; ev |= EB_BASSA; }
    if (da(3, !presente_ && vTamp < c[K_V_TAMPONE], t, 60000) && !segnTampone_) { segnTampone_ = true; ev |= EB_TAMPONE; }
    bool risalita = da(4, presente_ && vAuto > c[K_V_RIPRISTINO], t, 300000);
    if (risalita && (segnAssente_ || segnBassa_ || segnTampone_)) {
      segnAssente_ = segnBassa_ = segnTampone_ = false;
      ev |= EB_RIPRISTINO;
    }
    if (da(5, vAuto < c[K_V_AP], t, 600000)) apSpento_ = true;
    if (risalita) apSpento_ = false;
    return ev;
  }
  bool presente() const { return presente_; }
  bool apSpento() const { return apSpento_ && c[K_AP_SPEGNI]; }
  bool nuovaAssenza() { bool v = nuovaAssenza_; nuovaAssenza_ = false; return v; }  // anche se l'SMS e' gia' partito
 private:
  bool da(int i, bool cond, ms_t t, ms_t durata) {
    if (!cond) { attiva_[i] = false; return false; }
    if (!attiva_[i]) { attiva_[i] = true; inizio_[i] = t; }
    return t - inizio_[i] >= durata;
  }
  const Config &c;
  bool presente_ = true, segnAssente_ = false, segnBassa_ = false, segnTampone_ = false, apSpento_ = false, nuovaAssenza_ = false;
  bool attiva_[6] = {};
  ms_t inizio_[6] = {};
};

// ---------------------------------------------------------------- posizione
struct Posizione { bool valida = false; double lat = 0, lon = 0; int64_t utc = 0; };

inline double distanzaMetri(double la1, double lo1, double la2, double lo2) {
  const double g = M_PI / 180.0;
  double a = pow(sin((la2 - la1) * g / 2), 2) + cos(la1 * g) * cos(la2 * g) * pow(sin((lo2 - lo1) * g / 2), 2);
  return 2 * 6371000.0 * asin(sqrt(a < 1 ? a : 1));
}

// Decide quando accendere il GPS, quando l'auto si e' spostata e quando mandare una nuova posizione.
class Inseguimento {
 public:
  explicit Inseguimento(const Config &c) : c(c) {}
  void avvia(ms_t t) { attivo_ = true; haRif_ = furto_ = false; lontani_ = letture_ = inviati_ = 0; accesoFino_ = t + 600000; sospettoFino_ = 0; ultimoControllo_ = t; }
  void ferma() { attivo_ = furto_ = haRif_ = false; accesoFino_ = sospettoFino_ = 0; }
  void riferimento(double la, double lo) { haRif_ = true; rLat_ = la; rLon_ = lo; }
  bool haRiferimento() const { return haRif_; }
  double rifLat() const { return rLat_; }
  double rifLon() const { return rLon_; }
  bool furto() const { return furto_; }
  void sospetto(ms_t t) { if (attivo_ && c[K_GPS]) sospettoFino_ = t + 1800000; }  // sospetto: GPS acceso per 30 minuti
  void richiesta(ms_t t, ms_t durata) { if (accesoFino_ < t + durata) accesoFino_ = t + durata; }
  bool gps(ms_t t) {
    if (furto_) return true;
    if (attivo_ && c[K_GPS] && t - ultimoControllo_ >= 3600000) { ultimoControllo_ = t; richiesta(t, 180000); }
    return t < accesoFino_ || t < sospettoFino_;
  }
  // Da chiamare a ogni posizione valida. true = l'auto si e' spostata adesso.
  bool posizione(double la, double lo, ms_t t) {
    lat_ = la; lon_ = lo;
    if (!attivo_ || !c[K_GPS]) return false;
    if (!haRif_) {
      if (++letture_ >= 3) { riferimento(la, lo); accesoFino_ = t; }  // le prime letture sono meno precise
      return false;
    }
    if (furto_) return false;
    if (distanzaMetri(rLat_, rLon_, la, lo) > c[K_RAGGIO]) {
      if (accesoFino_ < t + 180000) accesoFino_ = t + 180000;
      if (++lontani_ >= 2) { furto_ = true; ultimoInvio_ = t; sLat_ = la; sLon_ = lo; return true; }
    } else {
      lontani_ = 0;
      accesoFino_ = t;  // controllo orario riuscito: GPS spento
    }
    return false;
  }
  void contaSms(int n) { inviati_ += n; }
  // true = e' ora di mandare una nuova posizione a "destinatari" numeri
  bool daInviare(ms_t t, int destinatari) {
    if (!furto_ || destinatari <= 0 || inviati_ + destinatari > c[K_MAX_SMS]) return false;
    if (t - ultimoInvio_ < (ms_t)c[K_INT_POS] * 60000) return false;
    if (distanzaMetri(sLat_, sLon_, lat_, lon_) < 50) return false;  // ferma: niente SMS inutili
    ultimoInvio_ = t; sLat_ = lat_; sLon_ = lon_;
    inviati_ += destinatari;
    return true;
  }
 private:
  const Config &c;
  bool attivo_ = false, haRif_ = false, furto_ = false;
  int lontani_ = 0, letture_ = 0, inviati_ = 0;
  double rLat_ = 0, rLon_ = 0, lat_ = 0, lon_ = 0, sLat_ = 0, sLon_ = 0;
  ms_t accesoFino_ = 0, sospettoFino_ = 0, ultimoControllo_ = 0, ultimoInvio_ = 0;
};

// ---------------------------------------------------------------- MPU6050: inclinazione e vibrazione (campioni a 10 Hz, in g)
class SensoreMovimento {
 public:
  explicit SensoreMovimento(const Config &c) : c(c) {}
  void riparti(ms_t t) { da_ = t; haRif_ = false; fuori_ = 0; energia_ = 0; }
  float gradi() const { return gradi_; }
  int vibrazione() const { return (int)(vib_ * 1000); }
  // 0 niente, 1 inclinazione, 2 vibrazione prolungata
  int campione(float x, float y, float z, ms_t t) {
    if (!pieno_) { fx_ = x; fy_ = y; fz_ = z; pieno_ = true; }
    vib_ = sqrtf((x - fx_) * (x - fx_) + (y - fy_) * (y - fy_) + (z - fz_) * (z - fz_));
    fx_ += (x - fx_) * 0.1f; fy_ += (y - fy_) * 0.1f; fz_ += (z - fz_) * 0.1f;
    if (!haRif_) {
      gradi_ = 0;
      if (t - da_ >= 10000) { rx_ = fx_; ry_ = fy_; rz_ = fz_; haRif_ = true; }  // le sospensioni si assestano
      return 0;
    }
    float n = sqrtf((fx_ * fx_ + fy_ * fy_ + fz_ * fz_) * (rx_ * rx_ + ry_ * ry_ + rz_ * rz_));
    float k = n > 0.01f ? (fx_ * rx_ + fy_ * ry_ + fz_ * rz_) / n : 1;
    gradi_ = acosf(k > 1 ? 1 : k < -1 ? -1 : k) * 57.29578f;
    fuori_ = gradi_ * 10 > c[K_GRADI] ? fuori_ + 1 : 0;
    // 40 campioni sopra soglia che superano quelli tranquilli: circa 4 s di scosse, non un colpo singolo
    if (vib_ * 1000 > c[K_VIBRA]) energia_ += 1; else if (energia_ > 0) energia_ -= 0.5f;
    if (fuori_ >= 30) { riparti(t); return 1; }
    if (energia_ >= 40) { riparti(t); return 2; }
    return 0;
  }
 private:
  const Config &c;
  bool pieno_ = false, haRif_ = false;
  float fx_ = 0, fy_ = 0, fz_ = 0, rx_ = 0, ry_ = 0, rz_ = 0, gradi_ = 0, vib_ = 0, energia_ = 0;
  int fuori_ = 0;
  ms_t da_ = 0;
};

// ---------------------------------------------------------------- PIN
class GuardiaPin {  // cinque errori di fila = 15 minuti di blocco
 public:
  enum Risposta { GIUSTO, SBAGLIATO, BLOCCATO };
  uint8_t errori = 0;
  void avvia(uint8_t e, ms_t t) { errori = e; if (e >= 5) fino_ = t + 900000; }  // un riavvio non azzera il blocco
  Risposta prova(const std::string &dato, const std::string &pin, ms_t t) {
    if (t < fino_) return BLOCCATO;
    if (errori >= 5) errori = 0;
    if (dato.size() == pin.size() && !pin.empty() && dato == pin) { errori = 0; return GIUSTO; }
    if (++errori >= 5) { fino_ = t + 900000; return BLOCCATO; }
    return SBAGLIATO;
  }
  int restano(ms_t t) const { return t < fino_ ? (int)((fino_ - t + 999) / 1000) : 0; }
 private:
  ms_t fino_ = 0;
};

inline bool pinValido(const std::string &p) {
  if (p.size() < 4 || p.size() > 8) return false;
  for (char ch : p) if (ch < '0' || ch > '9') return false;
  return true;
}

// ---------------------------------------------------------------- numeri di telefono e SMS
// Toglie spazi, trattini e punti, trasforma 00 in +. Vuoto se non e' un numero internazionale valido.
inline std::string normalizzaNumero(const std::string &s) {
  std::string n;
  for (char ch : s) {
    if (ch >= '0' && ch <= '9') n += ch;
    else if (ch == '+' && n.empty()) n += ch;
    else if (ch == ' ' || ch == '-' || ch == '.' || ch == '(' || ch == ')') continue;
    else return "";
  }
  if (n.rfind("00", 0) == 0) n = "+" + n.substr(2);
  return n.size() >= 9 && n.size() <= 16 && n[0] == '+' ? n : "";
}

enum TipoComando : uint8_t { CMD_IGNOTO, CMD_STATO, CMD_POSIZIONE, CMD_INSERISCI, CMD_DISINSERISCI, CMD_SIRENA_OFF, CMD_BLOCCA, CMD_SBLOCCA };
struct ComandoSms { TipoComando tipo = CMD_IGNOTO; std::string pin; bool serve_pin = false; };

inline ComandoSms leggiComando(const std::string &testo) {
  std::vector<std::string> p;
  std::string w;
  for (char ch : testo + " ") {
    if (ch == ' ' || ch == '\r' || ch == '\n' || ch == '\t') { if (!w.empty()) p.push_back(w); w.clear(); }
    else w += (ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
  }
  ComandoSms r;
  if (p.empty()) return r;
  if (p.size() == 1 && p[0] == "STATO") r.tipo = CMD_STATO;
  else if (p.size() == 1 && p[0] == "POSIZIONE") r.tipo = CMD_POSIZIONE;
  else if (p.size() == 1 && p[0] == "INSERISCI") r.tipo = CMD_INSERISCI;
  else if (p.size() == 2 && p[0] == "SIRENA" && p[1] == "OFF") r.tipo = CMD_SIRENA_OFF;
  else if (p.size() <= 2 && (p[0] == "DISINSERISCI" || p[0] == "BLOCCA" || p[0] == "SBLOCCA")) {
    r.tipo = p[0] == "BLOCCA" ? CMD_BLOCCA : p[0] == "SBLOCCA" ? CMD_SBLOCCA : CMD_DISINSERISCI;
    r.serve_pin = true;
    if (p.size() == 2) r.pin = p[1];
  }
  return r;
}

// Solo caratteri sicuri per un SMS in modo testo: niente CTRL-Z o ESC, niente accentate, massimo 160.
inline std::string testoSms(const std::string &s) {
  std::string o;
  for (size_t i = 0; i < s.size() && o.size() < 160; i++) {
    unsigned char a = s[i];
    if (a >= 32 && a < 127) { o += (char)a; continue; }
    if (a == 0xC3 && i + 1 < s.size()) {
      unsigned char b = (unsigned char)s[++i] | 0x20;
      o += b >= 0xA0 && b <= 0xA5 ? 'a' : b >= 0xA8 && b <= 0xAB ? 'e' : b >= 0xAC && b <= 0xAF ? 'i' : b >= 0xB2 && b <= 0xB6 ? 'o' : b >= 0xB9 && b <= 0xBC ? 'u' : '?';
    } else if (a == '\n') o += ' ';
    else if (a >= 0xC0) o += '?';
  }
  return o;
}

// Divide una riga AT in campi, rispettando le virgolette.
inline std::vector<std::string> campiAt(const std::string &r) {
  std::vector<std::string> v(1);
  bool q = false;
  for (char ch : r) {
    if (ch == '"') q = !q;
    else if (ch == ',' && !q) v.emplace_back();
    else v.back() += ch;
  }
  return v;
}

// ---------------------------------------------------------------- ora
inline int64_t giorniCivili(int a, int m, int g) {  // giorni dal 1/1/1970
  a -= m <= 2;
  int64_t era = (a >= 0 ? a : a - 399) / 400;
  unsigned y = (unsigned)(a - era * 400), d = (153u * (m + (m > 2 ? -3 : 9)) + 2) / 5 + g - 1, e = y * 365 + y / 4 - y / 100 + d;
  return era * 146097 + (int64_t)e - 719468;
}

inline int64_t utcDa(int a, int m, int g, int h, int mi, int s) {  // 0 se non plausibile
  if (a < 2026 || a > 2060 || m < 1 || m > 12 || g < 1 || g > 31 || h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 60) return 0;
  return giorniCivili(a, m, g) * 86400 + h * 3600 + mi * 60 + s;
}

// "yy/MM/dd,hh:mm:ss+zz" (zz in quarti d'ora): formato di AT+CCLK? e della data degli SMS.
inline int64_t utcDaRete(const std::string &s) {
  int a, m, g, h, mi, se, z = 0;
  char segno = '+';
  if (sscanf(s.c_str(), "%2d/%2d/%2d,%2d:%2d:%2d%c%2d", &a, &m, &g, &h, &mi, &se, &segno, &z) < 6) return 0;
  int64_t t = utcDa(2000 + a, m, g, h, mi, se);
  if (!t || z > 56) return 0;
  return t - (segno == '-' ? -1 : 1) * (int64_t)z * 900;
}

// Risposta di AT+CGPSINFO (manuale SIMCom A76XX):
// +CGPSINFO: ddmm.mmmmmm,N,dddmm.mmmmmm,E,ddmmyy,hhmmss.ss,alt,velocita,rotta - campi vuoti senza segnale.
inline Posizione leggiGpsInfo(const std::string &riga) {
  Posizione p;
  size_t i = riga.find("+CGPSINFO:");
  if (i == std::string::npos) return p;
  std::vector<std::string> f = campiAt(riga.substr(i + 10));
  if (f.size() < 6) return p;
  for (auto &x : f) while (!x.empty() && x[0] == ' ') x.erase(0, 1);
  if (f[0].empty() || f[2].empty() || (f[1] != "N" && f[1] != "S") || (f[3] != "E" && f[3] != "W")) return p;
  auto gradi = [](const std::string &s, double &out) {
    char *fine;
    double v = strtod(s.c_str(), &fine);
    if (*fine || !(v >= 0) || v > 18000) return false;
    double g = floor(v / 100), m = v - g * 100;
    if (m >= 60) return false;
    out = g + m / 60;
    return true;
  };
  if (!gradi(f[0], p.lat) || !gradi(f[2], p.lon) || p.lat > 90 || p.lon > 180) return p;
  if (p.lat == 0 && p.lon == 0) return p;
  if (f[1] == "S") p.lat = -p.lat;
  if (f[3] == "W") p.lon = -p.lon;
  if (f[4].size() == 6 && f[5].size() >= 6) {
    int d = atoi(f[4].c_str()), o = atoi(f[5].substr(0, 6).c_str());
    p.utc = utcDa(2000 + d % 100, d / 100 % 100, d / 10000, o / 10000, o / 100 % 100, o % 100);
  }
  p.valida = true;
  return p;
}
