// PBKDF2-HMAC-SHA256 semplice, solo per le prove sul PC. Sull'ESP32 il calcolo lo fa mbedTLS.
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
enum mbedtls_md_type_t { MBEDTLS_MD_SHA256 };
struct Sha {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  void giro(const uint8_t *p) {
    static const uint32_t K[64] = {
      0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
      0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
      0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
      0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    auto r = [](uint32_t x, int n) { return x >> n | x << (32 - n); };
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + (r(w[i - 15], 7) ^ r(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (r(w[i - 2], 17) ^ r(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(v, h, sizeof v);
    for (int i = 0; i < 64; i++) {
      uint32_t a = v[7] + (r(v[4], 6) ^ r(v[4], 11) ^ r(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + K[i] + w[i], b = (r(v[0], 2) ^ r(v[0], 13) ^ r(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
      for (int k = 7; k > 0; k--) v[k] = v[k - 1];
      v[4] += a; v[0] = a + b;
    }
    for (int i = 0; i < 8; i++) h[i] += v[i];
  }
};
inline std::string sha(std::string m) {
  uint64_t n = m.size() * 8; m += (char)0x80; while (m.size() % 64 != 56) m += (char)0; for (int i = 7; i >= 0; i--) m += (char)(n >> (i * 8));
  Sha s; for (size_t i = 0; i < m.size(); i += 64) s.giro((const uint8_t *)m.data() + i);
  std::string o; for (uint32_t x : s.h) for (int i = 3; i >= 0; i--) o += (char)(x >> (i * 8)); return o;
}
inline std::string hmac(const std::string &k, const std::string &m) { std::string a(64, 0x36), b(64, 0x5c); for (size_t i = 0; i < k.size(); i++) { a[i] ^= k[i]; b[i] ^= k[i]; } return sha(b + sha(a + m)); }
inline int mbedtls_pkcs5_pbkdf2_hmac_ext(mbedtls_md_type_t, const unsigned char *p, size_t np, const unsigned char *s, size_t ns, unsigned giri, uint32_t n, unsigned char *out) {
  if (np > 64 || n != 32) return -1;
  std::string k((const char *)p, np), u = hmac(k, std::string((const char *)s, ns) + std::string("\0\0\0\1", 4)), x = u;
  for (unsigned i = 1; i < giri; i++) { u = hmac(k, u); for (int j = 0; j < 32; j++) x[j] ^= u[j]; }
  memcpy(out, x.data(), 32); return 0;
}
