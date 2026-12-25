// secrets.example.h - Copia questo file in secrets.h e cambia i valori.
// secrets.h non va pubblicato. I valori servono solo per il primo collegamento.
// Al primo accesso la pagina fa scegliere una nuova password Wi-Fi e la password di 6 cifre: qui non c'e'.
// I numeri di telefono si inseriscono solo dalla pagina web.
#pragma once

#define AP_NOME_PREDEFINITO "ESP-Setup"          // nome rete neutro, non deve far capire che c'e' un antifurto
#define AP_PASSWORD_PREDEFINITA "CAMBIA_QUESTA_PASSWORD"  // da 8 a 63 caratteri
