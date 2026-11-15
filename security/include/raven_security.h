#pragma once
/*
 * RAVEN Security Module — Phase 4
 *
 * Implements the custom secure channel described in the synopsis:
 *   1. Diffie-Hellman key exchange  → shared secret
 *   2. AES-128 (CBC mode)           → encrypt all subsequent messages
 *   3. RSA server authentication    → prevent MITM on DH exchange
 *
 * Note: This is an educational implementation.
 * Production systems must use a vetted library such as OpenSSL / TLS 1.3.
 */
#include <cstdint>
#include <string>
#include <vector>

namespace raven {
namespace security {

// ── Diffie-Hellman ────────────────────────────────────────────────────────────

struct DHParams {
    uint64_t p;   ///< prime modulus (use a larger prime in practice)
    uint64_t g;   ///< generator
};

/// Well-known DH parameters for the RAVEN demo.
/// Real systems use 2048-bit or larger primes (RFC 3526).
inline DHParams default_dh_params() { return {23, 5}; } // tiny for demo

struct DHKeyPair {
    uint64_t private_key;
    uint64_t public_key;
};

/// Generate a DH key pair given `p` and `g`.
DHKeyPair dh_generate(const DHParams& params);

/// Compute the shared secret: (peer_public ^ private_key) mod p
uint64_t dh_compute_shared(const DHParams& params,
                            uint64_t peer_public,
                            uint64_t private_key);

// ── AES-128 (educational, simplified) ────────────────────────────────────────

/// Derive a 16-byte AES key from a 64-bit shared secret.
std::vector<uint8_t> derive_aes_key(uint64_t shared_secret);

/// Encrypt plaintext using AES-128 CBC with zero IV (demo only).
/// Returns ciphertext (padded to 16-byte boundary with PKCS#7).
std::vector<uint8_t> aes_encrypt(const std::vector<uint8_t>& key,
                                  const std::string& plaintext);

/// Decrypt ciphertext and return plaintext. Returns empty on error.
std::string aes_decrypt(const std::vector<uint8_t>& key,
                         const std::vector<uint8_t>& ciphertext);

// ── RSA authentication (educational, tiny keys) ───────────────────────────────

struct RSAKeyPair {
    uint64_t n;   ///< modulus
    uint64_t e;   ///< public exponent
    uint64_t d;   ///< private exponent
};

/// Generate a small RSA key pair (demo — not secure, use 2048-bit in practice).
RSAKeyPair rsa_generate_demo_keypair();

/// Sign a message hash using the private key: sig = hash^d mod n
uint64_t rsa_sign(const RSAKeyPair& key, uint64_t hash);

/// Verify a signature using the public key: check sig^e mod n == hash
bool rsa_verify(uint64_t n, uint64_t e, uint64_t hash, uint64_t sig);

/// djb2 hash of a string, truncated to 32 bits (demo use only).
uint64_t simple_hash(const std::string& s);

} // namespace security
} // namespace raven

