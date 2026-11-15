#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace raven {
namespace security {

struct DHParams {
    uint64_t p;
    uint64_t g;
};

inline DHParams default_dh_params() { return {23, 5}; }

struct DHKeyPair {
    uint64_t private_key;
    uint64_t public_key;
};

DHKeyPair dh_generate(const DHParams& params);

uint64_t dh_compute_shared(const DHParams& params,
                            uint64_t peer_public,
                            uint64_t private_key);

std::vector<uint8_t> derive_aes_key(uint64_t shared_secret);

std::vector<uint8_t> aes_encrypt(const std::vector<uint8_t>& key,
                                  const std::string& plaintext);

std::string aes_decrypt(const std::vector<uint8_t>& key,
                         const std::vector<uint8_t>& ciphertext);

struct RSAKeyPair {
    uint64_t n;
    uint64_t e;
    uint64_t d;
};

RSAKeyPair rsa_generate_demo_keypair();

uint64_t rsa_sign(const RSAKeyPair& key, uint64_t hash);

bool rsa_verify(uint64_t n, uint64_t e, uint64_t hash, uint64_t sig);

uint64_t simple_hash(const std::string& s);

}
}
