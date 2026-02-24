#ifndef DAPCERTIFICATEINTERFACE_H
#define DAPCERTIFICATEINTERFACE_H

#include <string>
#include <map>
#include <variant>
#include <vector>
#include <ctime>

// Prefer real SDK types when available; provide a safe fallback for consumers
#if __has_include("dap_enc_key.h")
#include "dap_enc_key.h"
// Forward declare dap_cert_t for headers that use it as an opaque pointer
extern "C" { typedef struct dap_cert dap_cert_t; }
#else
// Fallback forward declarations when SDK headers are not visible to this TU
extern "C" {
    typedef struct dap_cert dap_cert_t;
    typedef struct dap_sign dap_sign_t;
}
#endif

class DapCertificateInterface
{
public:
    // Certificate access key types
    enum class AccessKeyType {
        Public = 0,
        PublicAndPrivate = 1,
        Error = -1
    };

    // Supported metadata value types
    using MetadataValue = std::variant<std::string, bool, int, std::time_t, std::vector<uint8_t>>;
    using MetadataMap = std::map<std::string, MetadataValue>;
    
    struct OperationResult {
        bool success;
        std::string errorMessage;
        
        OperationResult(bool s = true, const std::string& msg = "") 
            : success(s), errorMessage(msg) {}
    };
    
    // Certificate creation result
    struct CertificateResult {
        bool success;
        std::string errorMessage;
        dap_cert_t* certificate;
        
        CertificateResult(bool s = false, const std::string& msg = "", dap_cert_t* cert = nullptr)
            : success(s), errorMessage(msg), certificate(cert) {}
    };

public:
    DapCertificateInterface() = default;
    ~DapCertificateInterface() = default;
    
    // Certificate operations
    static CertificateResult createCertificate(const std::string& certName, dap_enc_key_type_t keyType);
    static CertificateResult createCertificateWithSeed(const std::string& certName, dap_enc_key_type_t keyType, const std::string& seed);
    static OperationResult addMetadata(dap_cert_t* cert, const MetadataMap& metadata);
    static OperationResult saveCertificate(dap_cert_t* cert, const std::string& directoryPath);
    static CertificateResult loadCertificateFromFile(const std::string& filePath);
    static CertificateResult loadCertificate(const std::string& certPathOrName);
    static std::pair<bool, std::string> getPublicKey(dap_cert_t* cert, const std::string& format = "hex");
    static std::pair<bool, std::string> getPublicKeyFromPath(const std::string& certPathOrName, const std::string& format = "hex");
    static AccessKeyType getAccessKeyType(const std::string& certFilePath);
    static bool isFilePath(const std::string& input);
    static std::vector<std::string> getSupportedSignatureTypes();
    // Returns public key hash string for the given certificate; empty string on error
    static std::string getPublicKeyHash(dap_cert_t* cert);
    
    // Returns all metadata from certificate as string map; empty map if no metadata or on error
    static std::map<std::string, std::string> getMetadata(dap_cert_t* cert);
    
    static CertificateResult createPublicCertificateFromCertificate(dap_cert_t* sourceCert, const std::string& newCertName);
    
    /**
     * @brief Verify digital signature against data using public key hash
     * 
     * Deserializes the signature from raw bytes, verifies the cryptographic
     * signature against the provided data, then checks that the public key hash
     * extracted from the signature matches the expected hash.
     * 
     * @param a_signBytes Raw signature bytes (serialized dap_sign_t)
     * @param a_signSize Size of signature data
     * @param a_data Data that was signed
     * @param a_dataSize Size of signed data
     * @param a_expectedPKeyHash Expected public key hash string (hex format)
     * @return true if signature is valid AND public key hash matches
     */
    static bool verifySignature(const uint8_t* a_signBytes, size_t a_signSize,
                                const void* a_data, size_t a_dataSize,
                                const std::string& a_expectedPKeyHash);

    static dap_enc_key_t* getPrivateKeyFromCertificate(dap_cert_t* cert);
    
    // Digital signature operations  
    static std::pair<bool, std::vector<uint8_t>> createSignature(dap_cert_t* cert, const std::vector<uint8_t>& data);
    static std::pair<bool, std::vector<uint8_t>> createSignature(const std::string& certPath, const std::vector<uint8_t>& data);
    static bool verifySignature(dap_cert_t* cert, const std::vector<uint8_t>& data, const std::vector<uint8_t>& signature);
    static bool verifySignature(const std::string& certPath, const std::vector<uint8_t>& data, const std::vector<uint8_t>& signature);

    // Convenience method for signing data from certificate path
    static OperationResult signData(const std::string& certPath,
                                    const std::vector<uint8_t>& data,
                                    std::vector<uint8_t>& signatureOut);
    
    // Key serialization utilities
    static std::pair<bool, std::vector<uint8_t>> serializePublicKey(dap_cert_t* cert);
    static std::pair<bool, std::vector<uint8_t>> serializePublicKey(const std::string& certPath);
    
private:
    // New private method: load certificate without adding to SDK registry
    static CertificateResult loadCertificateFromFileWithoutRegistry(const std::string& filePath);
    
    static void addMetadataByType(dap_cert_t* cert, const std::string& key, const MetadataValue& value);
    static bool isValidCertificateName(const std::string& certName);
    static bool isValidDirectoryPath(const std::string& directoryPath);
};

#endif // DAPCERTIFICATEINTERFACE_H 