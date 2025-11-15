#ifndef DAPCOMMONINTERFACE_H
#define DAPCOMMONINTERFACE_H

#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>

// C functions from SDK (no Qt)
extern "C" {
    // SHA3-256 (Keccak) from FIPS202
    void sha3_256(unsigned char *output, const unsigned char *input, unsigned int inputByteLen);
    // SHA-256 from sphincsplus
    void sha256(uint8_t *out, const uint8_t *in, size_t inlen);
}

/**
 * @brief Common interface for cryptographic operations using DAP SDK
 * 
 * This class provides pure C++ implementations of common cryptographic
 * functions without Qt dependencies, using DAP SDK directly.
 */
class DapCommonInterface
{
public:
    DapCommonInterface();
    ~DapCommonInterface();

    /**
     * @brief Calculate SHA3 hash using DAP SDK
     * @param data Input data as byte array
     * @param size Size of input data
     * @return Hex string representation of hash
     */
    static std::string calculateSHA3Hash(const char* data, size_t size);

    /**
     * @brief Calculate SHA256 hash for wallet version 1
     * @param data Input data as byte array
     * @param size Size of input data
     * @return Hex string representation of hash with "0x" prefix
     */
    static std::string calculateSHA256Hash(const char* data, size_t size);

private:
    // Helper functions
    static std::string bytesToHex(const unsigned char* bytes, size_t length);
};

#endif // DAPCOMMONINTERFACE_H
