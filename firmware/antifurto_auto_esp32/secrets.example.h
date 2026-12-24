// secrets.example.h - Copia questo file in secrets.h e cambia i valori.
// secrets.h non va pubblicato. I valori servono solo al primo avvio: poi si cambiano dalla pagina web.
// I numeri di telefono si inseriscono solo dalla pagina web.
#pragma once

#define AP_NOME_PREDEFINITO "ESP-Setup"          // nome rete neutro, non deve far capire che c'e' un antifurto
#define AP_PASSWORD_PREDEFINITA "CAMBIA_QUESTA_PASSWORD"  // da 8 a 63 caratteri
#define PIN_PREDEFINITO "000000"                 // da 4 a 8 cifre. Finche' resta questo, i comandi SMS con PIN sono rifiutati
