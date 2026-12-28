#pragma once
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

// Public libsodium C ABI subset. Supports systems with runtime library only.
#if __has_include(<sodium.h>)
#include <sodium.h>
#else
extern "C" {
int sodium_init(void);
const char* sodium_version_string(void);
int crypto_hash_sha256(unsigned char*, const unsigned char*, unsigned long long);
int crypto_core_ed25519_is_valid_point(const unsigned char*);
int crypto_sign_ed25519_verify_detached(const unsigned char*, const unsigned char*,
                                        unsigned long long, const unsigned char*);
}
#endif

namespace rc {
using Buf = std::string;
using View = std::string_view;
using U = std::uint64_t;
constexpr U MAX_UINT = (U{1} << 53) - 1;
constexpr U MAX_H = 0xffffffff;
inline void require(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}
inline unsigned byte(char c) { return static_cast<unsigned char>(c); }
inline const unsigned char* raw(View b) { return reinterpret_cast<const unsigned char*>(b.data()); }
inline Buf hex(View b) {
    static constexpr char alphabet[] = "0123456789abcdef";
    Buf s;
    s.reserve(2 * b.size());
    for (unsigned char c : b) {
        s += alphabet[c >> 4];
        s += alphabet[c & 15];
    }
    return s;
}
inline Buf unhex(View s) {
    auto nibble = [](char c) -> int {
        if ('0' <= c && c <= '9') return c - '0';
        if ('a' <= c && c <= 'f') return c - 'a' + 10;
        throw std::runtime_error("non-canonical hex");
    };
    require(s.size() % 2 == 0, "odd hex length");
    Buf b;
    b.reserve(s.size()/2);
    for (size_t i = 0; i < s.size(); i += 2)
        b += char(16*nibble(s[i]) + nibble(s[i+1]));
    return b;
}
inline Buf reverse(View b) { return Buf(b.rbegin(), b.rend()); }
inline Buf sha(View b) {
    Buf out(32, 0);
    require(crypto_hash_sha256(reinterpret_cast<unsigned char*>(out.data()), raw(b), b.size()) == 0,
            "hash backend");
    return out;
}
inline Buf twice(View b) { return sha(sha(b)); }
inline U big(View s) {
    require(s.size() <= 8, "integer width");
    U n = 0;
    for (unsigned char c : s) n = (n << 8) | c;
    return n;
}
inline U little(View s) { return big(reverse(s)); }

// E(x), restricted CBOR. The API distinguishes text, bytes and unsigned values.
// list() takes only already encoded items.
inline Buf prefix(unsigned major, U n) {
    require(n <= MAX_UINT, "CBOR overflow");
    if (n < 24) return Buf(1, char(32*major + n));
    int e = n <= 255 ? 0 : n <= 65535 ? 1 : n <= MAX_H ? 2 : 3;
    Buf b(1, char(32*major + 24 + e));
    for (int i = (1 << e) - 1; i >= 0; --i) b += char(n >> (8*i));
    return b;
}
inline Buf u(U n) { return prefix(0, n); }
inline Buf bin(View b) { return prefix(2, b.size()).append(b); }
inline Buf txt(View s) { return prefix(3, s.size()).append(s); }
inline Buf list(std::initializer_list<Buf> parts) {
    Buf b = prefix(4, parts.size());
    for (const auto &p : parts) b += p;
    return b;
}
inline const Buf BTC0 = unhex("0f9188f13cb7b2c71f2a335e3a4fc328bf5beb436012afca590b1a11466e2206");
} // namespace rc
