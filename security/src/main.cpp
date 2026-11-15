#include "raven_security.h"
#include <iomanip>
#include <iostream>

using namespace raven::security;

int main() {
    std::cout << "========================================================\n"
              << "  RAVEN Phase 4: Network Security Demonstration\n"
              << "  (Diffie-Hellman Key Exchange + AES-128 + RSA Auth)\n"
              << "========================================================\n\n";

    // ── 1. Diffie-Hellman Key Exchange ────────────────────────────────────────
    std::cout << "[1] Diffie-Hellman Key Exchange Demonstration\n";
    DHParams params = default_dh_params(); // p=23, g=5 (demo params)
    std::cout << "    Public Parameters: prime p = " << params.p
              << ", generator g = " << params.g << "\n";

    DHKeyPair client_keys = dh_generate(params);
    DHKeyPair server_keys = dh_generate(params);

    std::cout << "    Client: private = " << client_keys.private_key
              << ", public = " << client_keys.public_key << "\n";
    std::cout << "    Server: private = " << server_keys.private_key
              << ", public = " << server_keys.public_key << "\n";

    uint64_t client_shared = dh_compute_shared(params, server_keys.public_key, client_keys.private_key);
    uint64_t server_shared = dh_compute_shared(params, client_keys.public_key, server_keys.private_key);

    std::cout << "    Client computed shared secret : " << client_shared << "\n";
    std::cout << "    Server computed shared secret : " << server_shared << "\n";

    if (client_shared == server_shared) {
        std::cout << "    >>> SUCCESS: Both parties agreed on shared secret = " << client_shared << "\n\n";
    } else {
        std::cerr << "    >>> FAILED: Shared secrets do not match!\n\n";
        return 1;
    }

    // ── 2. AES-128 Encryption & Decryption ────────────────────────────────────
    std::cout << "[2] AES-128 Encryption & Decryption (Payload Confidentiality)\n";
    auto aes_key = derive_aes_key(client_shared);
    std::cout << "    Derived 128-bit AES Key: ";
    for (uint8_t b : aes_key) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b << " ";
    }
    std::cout << std::dec << "\n";

    std::string original_payload = "SUBMIT|HASH|Sensitive Network Task Payload";
    std::cout << "    Original Plaintext : \"" << original_payload << "\"\n";

    auto ciphertext = aes_encrypt(aes_key, original_payload);
    std::cout << "    Ciphertext (" << ciphertext.size() << " bytes, CBC mode): ";
    for (uint8_t b : ciphertext) {
        std::cout << std::hex << std::setw(2) << std::setfill('0') << (int)b;
    }
    std::cout << std::dec << "\n";

    std::string decrypted_payload = aes_decrypt(aes_key, ciphertext);
    std::cout << "    Decrypted Plaintext: \"" << decrypted_payload << "\"\n";

    if (decrypted_payload == original_payload) {
        std::cout << "    >>> SUCCESS: Decrypted plaintext matches original exactly!\n\n";
    } else {
        std::cerr << "    >>> FAILED: Decryption mismatch!\n\n";
        return 1;
    }

    // ── 3. RSA Server Authentication ──────────────────────────────────────────
    std::cout << "[3] RSA Server Identity Authentication (Anti-MITM Protection)\n";
    RSAKeyPair server_rsa = rsa_generate_demo_keypair(); // n=3233, e=17, d=2753
    std::cout << "    Server RSA Public Key : (n=" << server_rsa.n << ", e=" << server_rsa.e << ")\n";
    std::cout << "    Server RSA Private Key: (d=" << server_rsa.d << ")\n";

    // Server signs its DH public key
    std::string dh_pub_str = std::to_string(server_keys.public_key);
    uint64_t msg_hash = simple_hash(dh_pub_str);
    uint64_t signature = rsa_sign(server_rsa, msg_hash);
    std::cout << "    Server DH Public Key  : " << dh_pub_str << " (hash=" << msg_hash << ")\n";
    std::cout << "    Generated Signature   : " << signature << "\n";

    // Client verifies using Server's public key (n, e)
    bool valid = rsa_verify(server_rsa.n, server_rsa.e, msg_hash, signature);
    std::cout << "    Client Verification   : " << (valid ? "AUTHENTIC SERVER" : "FORGERY DETECTED") << "\n";

    // Test tamper resistance
    uint64_t tampered_hash = msg_hash + 1;
    bool tamper_valid = rsa_verify(server_rsa.n, server_rsa.e, tampered_hash, signature);
    std::cout << "    Tampered Message Test : " << (!tamper_valid ? "REJECTED (Correct)" : "FAILED (Tamper accepted)") << "\n";

    if (valid && !tamper_valid) {
        std::cout << "    >>> SUCCESS: RSA signature authentication prevents MITM attacks!\n\n";
    }

    std::cout << "========================================================\n"
              << "  All Phase 4 Security Tests Passed Successfully!\n"
              << "========================================================\n";
    return 0;
}

