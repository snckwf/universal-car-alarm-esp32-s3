// Arduino finto per provare lo sketch vero sul PC: solo quello che usa antifurto_auto_esp32.ino.
#pragma once
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <string>
#include <vector>
#define PROGMEM
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define SERIAL_8N1 0
#define ADC_11db 3
#define portMAX_DELAY 0
#define pdMS_TO_TICKS(x) (x)
#define ESP_OK 0
#define ESP_RST_POWERON 1
inline uint64_t oraFinta = 1000;                 // millisecondi
inline std::map<int, int> piedini, tensioni;     // ingressi: HIGH se non impostati
class String {
 public:
  std::string s;
  String() {} String(const char *c) : s(c ? c : "") {} String(int n) : s(std::to_string(n)) {} String(const std::string &x) : s(x) {}
  const char *c_str() const { return s.c_str(); } size_t length() const { return s.size(); }
  bool operator==(const char *c) const { return s == c; } bool operator!=(const char *c) const { return s != c; }
  String operator+(const String &o) const { return String(s + o.s); }
};
inline String operator+(const char *a, const String &b) { return String(std::string(a) + b.s); }
struct SerialeFinta {
  std::string uscita; void begin(long, int = 0, int = 0, int = 0) {} void setRxBufferSize(int) {} int available() { return 0; } int read() { return -1; }
  void write(const uint8_t *d, size_t n) { uscita.append((const char *)d, n); }
  void printf(const char *f, ...) { char b[300]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); uscita += b; }
};
inline SerialeFinta Serial, Serial1;
struct EspFinto { int riavvii = 0; void restart() { riavvii++; } }; inline EspFinto ESP;
inline int digitalRead(int p) { return piedini.count(p) ? piedini[p] : HIGH; }
inline void digitalWrite(int p, int v) { piedini[p] = v; }
inline void pinMode(int, int) {} inline void analogSetPinAttenuation(int, int) {} inline void setCpuFrequencyMhz(int) {}
inline uint32_t analogReadMilliVolts(int p) { return tensioni.count(p) ? tensioni[p] : 2270; }
inline int esp_reset_reason() { return ESP_RST_POWERON; }
inline void vTaskDelay(int) {}
typedef int SemaphoreHandle_t; inline int presi = 0;
inline SemaphoreHandle_t xSemaphoreCreateRecursiveMutex() { return 1; }
inline void xSemaphoreTakeRecursive(int, int) { presi++; } inline void xSemaphoreGiveRecursive(int) { presi--; }
inline void xTaskCreatePinnedToCore(void (*)(void *), const char *, int, void *, int, void *, int) {}
inline uint64_t esp_timer_get_time() { return oraFinta * 1000; }
inline uint32_t esp_random() { static uint64_t x = 88172645463325252ULL; x ^= x << 13; x ^= x >> 7; x ^= x << 17; return (uint32_t)(x >> 16); }
inline void esp_fill_random(void *p, size_t n) { for (size_t i = 0; i < n; i++) ((uint8_t *)p)[i] = (uint8_t)esp_random(); }
struct esp_task_wdt_config_t { uint32_t timeout_ms, idle_core_mask; bool trigger_panic; };
inline int esp_task_wdt_reconfigure(esp_task_wdt_config_t *) { return 0; } inline int esp_task_wdt_init(esp_task_wdt_config_t *) { return 0; }
inline void esp_task_wdt_add(void *) {} inline void esp_task_wdt_reset() {}
typedef int gpio_num_t; inline void gpio_set_level(gpio_num_t, int) {}

// --- Wi-Fi
enum { WIFI_AP, WIFI_OFF, WIFI_POWER_8_5dBm };
struct WiFiFinto { std::string rete, pass; void persistent(bool) {} void mode(int) {} void softAP(const char *r, const char *p, int, int, int) { rete = r; pass = p; } void setTxPower(int) {} void softAPdisconnect(bool) {} };
inline WiFiFinto WiFi;

// --- I2C: nessun sensore
struct WireFinto { void begin(int, int, int) {} void setTimeOut(int) {} void beginTransmission(int) {} void write(int) {} int endTransmission(bool = true) { return 1; } int requestFrom(int, uint8_t) { return 0; } int read() { return 0; } };
inline WireFinto Wire;

// --- memoria permanente: resta dopo il "riavvio" del test
struct Preferences {
  std::map<std::string, std::string> m;
  void begin(const char *, bool) {} void clear() { m.clear(); } void remove(const char *k) { m.erase(k); }
  size_t putBytes(const char *k, const void *d, size_t n) { m[k] = std::string((const char *)d, n); return n; }
  size_t getBytesLength(const char *k) { return m.count(k) ? m[k].size() : 0; }
  size_t getBytes(const char *k, void *d, size_t n) { if (!m.count(k) || m[k].size() > n) return 0; memcpy(d, m[k].data(), m[k].size()); return m[k].size(); }
  size_t putString(const char *k, const char *v) { m[k] = v; return strlen(v); }
  String getString(const char *k, const char *s) { return m.count(k) ? String(m[k]) : String(s); }
  size_t putUInt(const char *k, uint32_t v) { return putBytes(k, &v, 4); }
  uint32_t getUInt(const char *k, uint32_t s) { uint32_t v = s; getBytes(k, &v, 4); return v; }
};

// --- server web: tiene l'elenco degli indirizzi e la risposta
enum HTTPMethod { HTTP_GET, HTTP_POST };
struct WebServer {
  struct Via { std::string u; HTTPMethod m; std::function<void()> f; };
  std::vector<Via> vie; std::function<void()> altro; std::map<std::string, std::string> argomenti, testate, uscita; int codice = 0, risposte = 0; std::string corpo;
  explicit WebServer(int) {}
  void collectHeaders(const char **, int) {} void on(const char *u, HTTPMethod m, std::function<void()> f) { vie.push_back({u, m, f}); }
  void onNotFound(std::function<void()> f) { altro = f; } void begin() {} void handleClient() {}
  String header(const char *n) { return testate.count(n) ? String(testate[n]) : String(); }
  String arg(const char *n) { return argomenti.count(n) ? String(argomenti[n]) : String(); } String arg(const String &n) { return arg(n.c_str()); }
  bool hasArg(const char *n) { return argomenti.count(n); } bool hasArg(const String &n) { return hasArg(n.c_str()); }
  void sendHeader(const char *a, const char *b) { uscita[a] = b; } void send(int c, const char *, const char *t) { codice = c; corpo = t; risposte++; } void send_P(int c, const char *a, const char *t) { send(c, a, t); }
  void chiama(const std::string &u, HTTPMethod m) { codice = 0; corpo.clear(); uscita.clear(); risposte = 0; for (auto &v : vie) if (v.u == u && v.m == m) { v.f(); return; } altro(); }
};
