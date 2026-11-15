/*
 * Diffie-Hellman Key Exchange (educational implementation)
 *
 * CN Security concept:
 *   Alice and Bob agree on public parameters (p, g).
 *   Alice: private=a, sends public=g^a mod p
 *   Bob  : private=b, sends public=g^b mod p
 *   Shared secret = (g^b)^a mod p = (g^a)^b mod p
 *
 * An eavesdropper sees g^a and g^b but cannot compute g^(ab) without
 * solving the discrete logarithm problem.
 *
 * NOTE: The parameters here are tiny for demonstration.
 * Production: use OpenSSL DH_new() with RFC-3526 group 14 (2048-bit prime).
 */
#include "raven_security.h"
#include <cstdlib>
#include <ctime>

namespace raven { namespace security {

// Modular exponentiation: base^exp mod mod  (right-to-left binary method)
static uint64_t mod_pow(uint64_t base, uint64_t exp, uint64_t mod) {
    uint64_t result = 1;
    base %= mod;
    while (exp > 0) {
        if (exp & 1) result = (__uint128_t)result * base % mod;
        base = (__uint128_t)base * base % mod;
        exp >>= 1;
    }
    return result;
}

DHKeyPair dh_generate(const DHParams& params) {
    // Private key: random in [2, p-2]
    static bool seeded = false;
    if (!seeded) { std::srand(static_cast<unsigned>(std::time(nullptr))); seeded = true; }
    uint64_t priv = 2 + (std::rand() % (params.p - 3));
    uint64_t pub  = mod_pow(params.g, priv, params.p);
    return {priv, pub};
}

uint64_t dh_compute_shared(const DHParams& params,
                            uint64_t peer_public,
                            uint64_t private_key) {
    return mod_pow(peer_public, private_key, params.p);
}

} } // namespace raven::security

