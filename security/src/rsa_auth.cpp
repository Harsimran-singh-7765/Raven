/*
 * RSA Authentication (educational, small keys)
 *
 * CN Security concept:
 *   The server signs the DH public key with its RSA private key.
 *   The client verifies the signature with the server's known public key.
 *   This prevents a MITM from substituting their own DH public key.
 *
 * Production: Use OpenSSL RSA_sign() / RSA_verify() with 2048-bit keys.
 */
#include "raven_security.h"

namespace raven { namespace security {

// Modular exponentiation (same as DH)
static uint64_t mod_pow(uint64_t base, uint64_t exp, uint64_t mod) {
    uint64_t result = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) result = (unsigned __int128)result * base % mod;
        base = (unsigned __int128)base * base % mod;
        exp >>= 1;
    }
    return result;
}

RSAKeyPair rsa_generate_demo_keypair() {
    // Hard-coded tiny demo key (p=61, q=53, n=3233, e=17, d=2753)
    // Source: https://en.wikipedia.org/wiki/RSA_(cryptosystem)#Example
    // DO NOT use in production — this is for illustration only.
    return {3233, 17, 2753};
}

uint64_t rsa_sign(const RSAKeyPair& key, uint64_t hash) {
    return mod_pow(hash % key.n, key.d, key.n);
}

bool rsa_verify(uint64_t n, uint64_t e, uint64_t hash, uint64_t sig) {
    uint64_t recovered = mod_pow(sig, e, n);
    return recovered == (hash % n);
}

uint64_t simple_hash(const std::string& s) {
    uint64_t h = 5381;
    for (unsigned char c : s)
        h = ((h << 5) + h) + c;
    return h;
}

} } // namespace raven::security

