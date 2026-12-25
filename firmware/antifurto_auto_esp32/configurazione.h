// configurazione.h - Tutte le impostazioni numeriche con nome, minimo, massimo e valore di serie.
// La stessa tabella serve a leggere, controllare e salvare i valori che arrivano dalla pagina web.
// File senza dipendenze da Arduino: si prova anche sul PC.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t ms_t;  // millisecondi a 64 bit: niente azzeramento dopo 49 giorni

constexpr int N_ZONE = 6;     // 0-3 portiere (ant sx, ant dx, post sx, post dx), 4 portellone, 5 cofano
constexpr int N_NUMERI = 3;

enum Variante : int32_t { AVV_CHIAVE = 0, AVV_START = 1 };
enum ModoFrecce : int32_t { FRECCE_IMPULSO = 0, FRECCE_MANTENUTO = 1 };
enum Avvisi : int32_t { AVV_ALLARMI = 1, AVV_SPOSTATA = 2, AVV_BATTERIE = 4, AVV_INSERIMENTO = 8 };

enum Campo : int {
  K_VARIANTE, K_PORTE,
  K_ZATT, K_ZATT_FINE = K_ZATT + N_ZONE - 1,   // 1 = attiva
  K_ZRIT, K_ZRIT_FINE = K_ZRIT + N_ZONE - 1,   // 1 = ritardata
  K_ZNC, K_ZNC_FINE = K_ZNC + N_ZONE - 1,      // 1 = contatto chiuso a porta chiusa
  K_USCITA, K_INGRESSO, K_SIRENA, K_MAXALL,
  K_SQUILLI, K_NOTTE, K_NOTTE_DA, K_NOTTE_A,
  K_FR_MODO, K_FR_IMPULSO, K_FR_PERIODO, K_FR_INS, K_FR_DIS, K_FR_ALL,
  K_BLOCCO, K_BLOCCO_PORTA,
  K_SENSORE, K_GRADI, K_VIBRA, K_GPS, K_RAGGIO,
  K_AVVISI, K_AVVISI_FINE = K_AVVISI + N_NUMERI - 1,
  K_INT_POS, K_MAX_SMS,
  K_V_ASSENTE, K_V_BASSA, K_V_TAMPONE, K_V_RIPRISTINO, K_V_AP, K_AP_SPEGNI,
  K_TARA_AUTO, K_TARA_TAMPONE,
  K_AUTO_INS, K_REINS,
  K_RADIO,                                     // 1 = ricevitore e telecomando 433 MHz montati (optional)
  N_CAMPI
};

struct DefCampo { const char *nome; int32_t minimo, massimo, serie; };

constexpr DefCampo CAMPI[N_CAMPI] = {
  {"variante", 0, 1, AVV_CHIAVE}, {"porte", 3, 5, 5},
  {"zatt0", 0, 1, 1}, {"zatt1", 0, 1, 1}, {"zatt2", 0, 1, 1}, {"zatt3", 0, 1, 1}, {"zatt4", 0, 1, 1}, {"zatt5", 0, 1, 1},
  {"zrit0", 0, 1, 0}, {"zrit1", 0, 1, 0}, {"zrit2", 0, 1, 0}, {"zrit3", 0, 1, 0}, {"zrit4", 0, 1, 0}, {"zrit5", 0, 1, 0},
  {"znc0", 0, 1, 0}, {"znc1", 0, 1, 0}, {"znc2", 0, 1, 0}, {"znc3", 0, 1, 0}, {"znc4", 0, 1, 0}, {"znc5", 0, 1, 0},
  {"uscita", 5, 60, 15}, {"ingresso", 5, 60, 15}, {"sirena", 20, 170, 150}, {"maxall", 1, 3, 3},  // secondi, secondi, secondi, numero
  {"squilli", 0, 1, 1}, {"notte", 0, 1, 0}, {"notteda", 0, 1439, 1320}, {"nottea", 0, 1439, 420},  // minuti del giorno
  {"frmodo", 0, 1, FRECCE_MANTENUTO}, {"frimp", 100, 1000, 250}, {"frper", 500, 1500, 750},        // ms
  {"frins", 0, 3, 1}, {"frdis", 0, 5, 2}, {"frall", 0, 1, 1},
  {"blocco", 0, 1, 1}, {"blporta", 0, 1, 0},
  {"sensore", 0, 1, 1}, {"gradi", 10, 150, 30}, {"vibra", 30, 500, 80}, {"gps", 0, 1, 1}, {"raggio", 50, 2000, 100},  // decimi di grado, mg, metri
  {"avv0", 0, 15, 7}, {"avv1", 0, 15, 7}, {"avv2", 0, 15, 7},
  {"intpos", 1, 30, 2}, {"maxsms", 1, 50, 20},                                                      // minuti, numero
  {"vass", 6000, 10000, 8000}, {"vbassa", 11000, 12600, 12000}, {"vtamp", 5400, 6500, 5800},        // millivolt
  {"vrip", 12100, 13000, 12400}, {"vap", 11000, 12500, 11900}, {"apoff", 0, 1, 1},
  {"taraa", 8000, 12000, 10000}, {"tarat", 8000, 12000, 10000},                                     // 10000 = coefficiente 1,0000
  {"autoins", 0, 60, 0}, {"reins", 0, 30, 0},                                                       // minuti, 0 = spento
  {"radio", 0, 1, 0},
};

struct Config {
  int32_t v[N_CAMPI];
  int32_t operator[](int i) const { return v[i]; }
  int32_t &operator[](int i) { return v[i]; }
  void diSerie() { for (int i = 0; i < N_CAMPI; i++) v[i] = CAMPI[i].serie; }

  // Una zona esiste se il profilo la prevede: con 3 porte spariscono le due portiere posteriori.
  bool zonaPresente(int z) const { return !(v[K_PORTE] == 3 && (z == 2 || z == 3)); }
  bool zonaUsata(int z) const { return zonaPresente(z) && v[K_ZATT + z]; }

  // Primo campo non valido, -1 se va tutto bene.
  int errore() const {
    for (int i = 0; i < N_CAMPI; i++) if (v[i] < CAMPI[i].minimo || v[i] > CAMPI[i].massimo) return i;
    if (v[K_PORTE] == 4) return K_PORTE;
    if (v[K_V_RIPRISTINO] < v[K_V_BASSA] + 100 || v[K_V_RIPRISTINO] < v[K_V_AP] + 100) return K_V_RIPRISTINO;  // isteresi
    return -1;
  }
};

inline int trovaCampo(const char *nome) {
  for (int i = 0; i < N_CAMPI; i++) if (!strcmp(CAMPI[i].nome, nome)) return i;
  return -1;
}

// Converte un numero intero scritto per esteso; rifiuta testo vuoto, lettere e valori fuori limite.
inline bool leggiIntero(const char *s, int32_t &out) {
  if (!s || !*s) return false;
  char *fine = nullptr;
  long n = strtol(s, &fine, 10);
  if (*fine || n < -1000000 || n > 1000000) return false;
  out = (int32_t)n;
  return true;
}
