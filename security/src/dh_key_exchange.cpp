#include "raven_security.h"
#include <cstdlib>
#include <ctime>

namespace raven { namespace security {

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

} }
