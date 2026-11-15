#include "raven_security.h"

namespace raven { namespace security {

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

} }
