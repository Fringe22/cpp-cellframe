#include "DapCertificateInterface.h"

#include <iostream>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <cstring>

// Include SDK headers
#include "dap_cert.h"
#include "dap_cert_file.h"
#include "dap_enc_key.h"
#include "dap_common.h"
#include "dap_binary_tree.h"
#include "dap_list.h"
#include "dap_hash.h"
#include "dap_sign.h"

namespace fs = std::filesystem;


DapCertificateInterface::CertificateResult 
DapCertificateInterface::createCertificate(const std::string& certName, dap_enc_key_type_t keyType)
{
    if(!isValidCertificateName(certName))
    {
        return CertificateResult(false, "Invalid certificate name provided");
    }
    
    if(keyType == DAP_ENC_KEY_TYPE_INVALID)
    {
        return CertificateResult(false, "Invalid key type");
    }
    
    dap_cert_t* cert = dap_cert_generate_mem(certName.c_str(), keyType);
    if(!cert)
    {
        return CertificateResult(false, "Failed to generate certificate in memory");
    }
    
    return CertificateResult(true, "", cert);
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::createCertificateWithSeed(const std::string& certName, dap_enc_key_type_t keyType, const std::string& seed)
{
    if(!isValidCertificateName(certName))
    {
        return CertificateResult(false, "Invalid certificate name provided");
    }
    
    if(keyType == DAP_ENC_KEY_TYPE_INVALID)
    {
        return CertificateResult(false, "Invalid key type");
    }
    
    if(seed.empty())
    {
        return CertificateResult(false, "Seed cannot be empty");
    }
    
    // Use the SDK function directly to create certificate with seed
    dap_cert_t* cert = dap_cert_generate_mem_with_seed(certName.c_str(), keyType, seed.c_str(), seed.length());
    if(!cert)
    {
        return CertificateResult(false, "Failed to generate certificate with seed in memory");
    }
    
    return CertificateResult(true, "", cert);
}

DapCertificateInterface::OperationResult 
DapCertificateInterface::addMetadata(dap_cert_t* cert, const MetadataMap& metadata)
{
    if(!cert)
    {
        return OperationResult(false, "Certificate pointer is null");
    }
    
    if(metadata.empty())
    {
        return OperationResult(true, ""); 
    }
    
    try 
    {
        for (const auto& [key, value] : metadata)
        {
            addMetadataByType(cert, key, value);
        }
        return OperationResult(true, "");
    }
    catch (const std::exception& e)
    {
        return OperationResult(false, std::string("Failed to add metadata: ") + e.what());
    }
}

DapCertificateInterface::OperationResult 
DapCertificateInterface::saveCertificate(dap_cert_t* cert, const std::string& directoryPath)
{
    if(!cert)
    {
        return OperationResult(false, "Certificate pointer is null");
    }
    
    if(!isValidDirectoryPath(directoryPath))
    {
        return OperationResult(false, "Invalid or non-writable directory path");
    }
    
    // Save certificate to specified directory using SDK function
    int result = dap_cert_save_to_folder(cert, directoryPath.c_str());
    if(result != 0)
    {
        return OperationResult(false, "Failed to save certificate to directory");
    }
    
    return OperationResult(true, "");
}

// NEW METHOD: Load certificate without adding to SDK registry
DapCertificateInterface::CertificateResult 
DapCertificateInterface::loadCertificateFromFileWithoutRegistry(const std::string& filePath)
{
    if(filePath.empty())
    {
        return CertificateResult(false, "File path is empty");
    }
    
    if(!fs::exists(filePath))
    {
        return CertificateResult(false, "Certificate file does not exist");
    }
    
    // Load file data manually to avoid dap_cert_add call that happens in dap_cert_file_load
    // This prevents crashes caused by improper SDK database usage
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if(!file.is_open())
    {
        return CertificateResult(false, "Failed to open certificate file");
    }
    
    // Get file size
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    if(fileSize <= 0)
    {
        return CertificateResult(false, "Certificate file is empty or invalid");
    }
    
    // Read file data into memory buffer
    std::vector<uint8_t> fileData(fileSize);
    if(!file.read(reinterpret_cast<char*>(fileData.data()), fileSize))
    {
        return CertificateResult(false, "Failed to read certificate file data");
    }
    
    // Note: file.close() not needed - destructor will handle it automatically
    // Explicit close() can cause double-close issues
    
    // Use dap_cert_mem_load directly - this is the safe alternative that avoids dap_cert_add
    // dap_cert_mem_load only parses the certificate data without adding it to global SDK registry
    dap_cert_t* cert = dap_cert_mem_load(fileData.data(), fileSize);
    if(!cert)
    {
        return CertificateResult(false, "Failed to parse certificate data from file");
    }
    
    return CertificateResult(true, "", cert);
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::loadCertificateFromFile(const std::string& filePath)
{
    return loadCertificateFromFileWithoutRegistry(filePath);
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::loadCertificate(const std::string& certPathOrName)
{
    if(certPathOrName.empty())
    {
        return CertificateResult(false, "Certificate path or name is empty");
    }
    
    if(isFilePath(certPathOrName))
    {
        return loadCertificateFromFileWithoutRegistry(certPathOrName);
    }
    else
    {
        return CertificateResult(false, "Certificate not found");
    }
}

std::pair<bool, std::string> 
DapCertificateInterface::getPublicKey(dap_cert_t* cert, const std::string& format)
{
    if(!cert)
    {
        return {false, ""};
    }
    
    char* pkeyStr = dap_cert_get_pkey_str(cert, format.c_str());
    if(!pkeyStr)
    {
        return {false, ""};
    }
    
    std::string result(pkeyStr);
    
    DAP_DELETE(pkeyStr);
    
    return {true, result};
}

std::pair<bool, std::string> 
DapCertificateInterface::getPublicKeyFromPath(const std::string& certPathOrName, const std::string& format)
{
    auto certResult = loadCertificateFromFileWithoutRegistry(certPathOrName);
    if(!certResult.success)
    {
        return {false, ""};
    }
    
    auto keyResult = getPublicKey(certResult.certificate, format);
    
    if(certResult.certificate)
    {
        dap_cert_delete(certResult.certificate);
    }
    
    return keyResult;
}

DapCertificateInterface::AccessKeyType 
DapCertificateInterface::getAccessKeyType(const std::string& certFilePath)
{
    auto certResult = loadCertificateFromFileWithoutRegistry(certFilePath);
    if(!certResult.success || !certResult.certificate)
    {
        return AccessKeyType::Error;
    }
    
    int privateKeySize = certResult.certificate->enc_key->priv_key_data_size;
    int publicKeySize = certResult.certificate->enc_key->pub_key_data_size;
    
    AccessKeyType result;
    if (privateKeySize == 0 && publicKeySize > 0)
    {
        result = AccessKeyType::Public;
    }
    else if (privateKeySize > 0 && publicKeySize > 0)
    {
        result = AccessKeyType::PublicAndPrivate;
    }
    else
    {
        // Invalid certificate - wrong key sizes
        result = AccessKeyType::Error;
    }
    
    dap_cert_delete(certResult.certificate);
    return result;
}

bool DapCertificateInterface::isFilePath(const std::string& input)
{
    return input.find('/') != std::string::npos ||
           input.find('\\') != std::string::npos ||
           input.find(".dcert") != std::string::npos ||
           input.find(".cert") != std::string::npos ||
           (input.length() >= 2 && input.substr(0, 2) == "./") ||
           (input.length() >= 3 && input.substr(0, 3) == "../") ||
           (input.length() >= 1 && input[0] == '/') ||
           (input.length() > 2 && input[1] == ':'); // Windows absolute path
}

std::vector<std::string> DapCertificateInterface::getSupportedSignatureTypes()
{
    return {"sig_dil", "sig_falcon", "dilithium", "falcon"};
}

void DapCertificateInterface::addMetadataByType(dap_cert_t* cert, const std::string& key, const MetadataValue& value)
{
    if(!cert || key.empty())
    {
        return;
    }
    
    const char* keyCStr = key.c_str();
    
    std::visit([cert, keyCStr](const auto& val) 
    {
        using T = std::decay_t<decltype(val)>;
        
        if constexpr (std::is_same_v<T, std::string>)
        {
            dap_cert_add_meta_string(cert, keyCStr, val.c_str());
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            dap_cert_add_meta_bool(cert, keyCStr, val);
        }
        else if constexpr (std::is_same_v<T, int>)
        {
            dap_cert_add_meta_int(cert, keyCStr, val);
        }
        else if constexpr (std::is_same_v<T, std::time_t>)
        {
            dap_cert_add_meta_time(cert, keyCStr, val);
        }
        else if constexpr (std::is_same_v<T, std::vector<uint8_t>>)
        {
            dap_cert_add_meta_custom(cert, keyCStr, 
                                   const_cast<void*>(static_cast<const void*>(val.data())), 
                                   val.size());
        }
    }, value);
}

bool DapCertificateInterface::isValidCertificateName(const std::string& certName)
{
    if(certName.empty())
    {
        return false;
    }
    
    if(certName.find("..") != std::string::npos)
    {
        return false;
    }
    
    const std::string invalidChars = "/\\:*?\"<>|";
    for (char c : invalidChars)
    {
        if(certName.find(c) != std::string::npos)
        {
            return false;
        }
    }
    
    return true;
}

bool DapCertificateInterface::isValidDirectoryPath(const std::string& directoryPath)
{
    if(directoryPath.empty())
    {
        return false;
    }
    
    try 
    {
        fs::path path(directoryPath);
        
        if(fs::exists(path))
        {
            return fs::is_directory(path);
        }
        else
        {
            std::error_code ec;
            fs::create_directories(path, ec);
            return !ec;
        }
    }
    catch (const std::exception&)
    {
        return false;
    }
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::createPublicCertificateFromCertificate(dap_cert_t* sourceCert, const std::string& newCertName)
{
    if(!sourceCert)
    {
        return CertificateResult(false, "Source certificate is null");
    }
    
    if(!sourceCert->enc_key)
    {
        return CertificateResult(false, "Source certificate has no encryption key");
    }
    
    if(!sourceCert->enc_key->pub_key_data || sourceCert->enc_key->pub_key_data_size == 0)
    {
        return CertificateResult(false, "Source certificate has no public key data");
    }
    
    if(!isValidCertificateName(newCertName))
    {
        return CertificateResult(false, "Invalid new certificate name");
    }
    
    // Create new empty certificate (following SDK pattern from dap_chain_node_cli_cmd.c)
    dap_cert_t* newCert = dap_cert_new(newCertName.c_str());
    if(!newCert)
    {
        return CertificateResult(false, "Failed to create new certificate");
    }
    
    // Create new encryption key with same type as source
    newCert->enc_key = dap_enc_key_new(sourceCert->enc_key->type);
    if(!newCert->enc_key)
    {
        dap_cert_delete(newCert);
        return CertificateResult(false, "Failed to create new encryption key");
    }
    
    // Set public key data size first
    newCert->enc_key->pub_key_data_size = sourceCert->enc_key->pub_key_data_size;
    
    // Allocate memory for public key data
    newCert->enc_key->pub_key_data = DAP_NEW_Z_SIZE(uint8_t, newCert->enc_key->pub_key_data_size);
    if(!newCert->enc_key->pub_key_data)
    {
        // Clean up properly on allocation failure
        newCert->enc_key->pub_key_data_size = 0;
        dap_cert_delete(newCert);
        return CertificateResult(false, "Failed to allocate memory for public key data");
    }
    
    std::memcpy(newCert->enc_key->pub_key_data, sourceCert->enc_key->pub_key_data, sourceCert->enc_key->pub_key_data_size);
    
    // Ensure private key data is explicitly NULL and size is 0
    newCert->enc_key->priv_key_data = NULL;
    newCert->enc_key->priv_key_data_size = 0;
    
    // Copy metadata if present (following pattern from SDK dap_cert.c and DumpCertificateCommand)
    if(sourceCert->metadata)
    {
        dap_list_t *metaList = dap_binary_tree_inorder_list(sourceCert->metadata);
        if(metaList)
        {
            dap_list_t *metaListItem = dap_list_first(metaList);
            int metadataCount = 0;
            
            while(metaListItem)
            {
                dap_cert_metadata_t *metaItem = (dap_cert_metadata_t *)metaListItem->data;
                if(metaItem && metaItem->key)
                {
                    dap_cert_add_meta(newCert, metaItem->key, metaItem->type, metaItem->value, metaItem->length);
                    metadataCount++;
                }
                metaListItem = metaListItem->next;
            }
            
            dap_list_free(metaList);
        }
    }
    
    return CertificateResult(true, "", newCert);
}

dap_enc_key_t* DapCertificateInterface::getPrivateKeyFromCertificate(dap_cert_t* cert)
{
    if(!cert)
    {
        return nullptr;
    }
    
    // Use SDK method to get keys from certificate
    // dap_cert_get_keys_from_certs expects array of certificates
    dap_cert_t* certs_array[1] = { cert };
    dap_enc_key_t* keys = dap_cert_get_keys_from_certs(certs_array, 1, 0);
    
    if(!keys || !keys->priv_key_data || keys->priv_key_data_size == 0)
    {
        if(keys)
        {
            dap_enc_key_delete(keys);
        }
        return nullptr;
    }
    
    // Return the duplicated key - caller is responsible for freeing it
    return keys;
}

// Digital signature operations
std::pair<bool, std::vector<uint8_t>> DapCertificateInterface::createSignature(dap_cert_t* cert, const std::vector<uint8_t>& data)
{
    if(!cert || !cert->enc_key || data.empty())
    {
        return {false, {}};
    }
    
    // Create signature using Cellframe SDK
    dap_sign_t* signature = dap_sign_create(cert->enc_key, data.data(), data.size());
    if(!signature)
    {
        return {false, {}};
    }
    
    // Get signature size and convert to vector
    uint64_t sigSize = dap_sign_get_size(signature);
    std::vector<uint8_t> result(reinterpret_cast<uint8_t*>(signature), 
                               reinterpret_cast<uint8_t*>(signature) + sigSize);
    
    DAP_DELETE(signature);
    return {true, result};
}

std::pair<bool, std::vector<uint8_t>> DapCertificateInterface::createSignature(const std::string& certPath, const std::vector<uint8_t>& data)
{
    auto certResult = loadCertificateFromFileWithoutRegistry(certPath);
    if(!certResult.success || !certResult.certificate)
    {
        return {false, {}};
    }
    
    auto sigResult = createSignature(certResult.certificate, data);
    
    dap_cert_delete(certResult.certificate);
    return sigResult;
}

bool DapCertificateInterface::verifySignature(dap_cert_t* cert, const std::vector<uint8_t>& data, const std::vector<uint8_t>& signature)
{
    if(!cert || data.empty() || signature.empty())
    {
        return false;
    }
    
    // Cast signature data to dap_sign_t structure
    if(signature.size() < sizeof(dap_sign_hdr_t))
    {
        return false;
    }
    
    dap_sign_t* sig = reinterpret_cast<dap_sign_t*>(const_cast<uint8_t*>(signature.data()));
    
    // Verify signature using Cellframe SDK
    int result = dap_sign_verify(sig, data.data(), data.size());
    return (result == 0);
}

bool DapCertificateInterface::verifySignature(const std::string& certPath, const std::vector<uint8_t>& data, const std::vector<uint8_t>& signature)
{
    auto certResult = loadCertificateFromFileWithoutRegistry(certPath);
    if(!certResult.success || !certResult.certificate)
    {
        return false;
    }
    
    bool result = verifySignature(certResult.certificate, data, signature);
    
    dap_cert_delete(certResult.certificate);
    return result;
}

// Key serialization utilities
std::pair<bool, std::vector<uint8_t>> DapCertificateInterface::serializePublicKey(dap_cert_t* cert)
{
    if(!cert || !cert->enc_key)
    {
        return {false, {}};
    }
    
    size_t pubKeySize = 0;
    uint8_t* pubKeyData = dap_enc_key_serialize_pub_key(cert->enc_key, &pubKeySize);
    
    if(!pubKeyData || pubKeySize == 0)
    {
        return {false, {}};
    }
    
    std::vector<uint8_t> result(pubKeyData, pubKeyData + pubKeySize);
    DAP_DELETE(pubKeyData);
    
    return {true, result};
}

std::pair<bool, std::vector<uint8_t>> DapCertificateInterface::serializePublicKey(const std::string& certPath)
{
    auto certResult = loadCertificateFromFileWithoutRegistry(certPath);
    if(!certResult.success || !certResult.certificate)
    {
        return {false, {}};
    }
    
    auto keyResult = serializePublicKey(certResult.certificate);
    
    dap_cert_delete(certResult.certificate);
    return keyResult;
}

// Convenience wrapper for creating signature and returning status+message
DapCertificateInterface::OperationResult 
DapCertificateInterface::signData(const std::string& certPath,
                                  const std::vector<uint8_t>& data,
                                  std::vector<uint8_t>& signatureOut)
{
    if(certPath.empty())
    {
        return OperationResult(false, "Certificate path is empty");
    }
    if(data.empty())
    {
        return OperationResult(false, "Data is empty");
    }

    auto sig = createSignature(certPath, data);
    if(!sig.first)
    {
        return OperationResult(false, "createSignature failed");
    }
    signatureOut = std::move(sig.second);
    return OperationResult(true, "");
}

std::string DapCertificateInterface::getPublicKeyHash(dap_cert_t* cert)
{
    if(!cert)
    {
        return std::string();
    }
    dap_hash_fast_t hash = {0};
    if(dap_cert_get_pkey_hash(cert, &hash))
    {
        return std::string();
    }
    char* hashStr = dap_chain_hash_fast_to_str_new(&hash);
    if(!hashStr)
    {
        return std::string();
    }
    std::string result(hashStr);
    DAP_DELETE(hashStr);
    return result;
}

std::map<std::string, std::string> DapCertificateInterface::getMetadata(dap_cert_t* cert)
{
    std::map<std::string, std::string> metadata;
    
    if(!cert || !cert->metadata)
    {
        return metadata;
    }
    
    dap_list_t* metaList = dap_binary_tree_inorder_list(cert->metadata);
    if(!metaList)
    {
        return metadata;
    }
    
    dap_list_t* metaListItem = dap_list_first(metaList);
    while(metaListItem)
    {
        dap_cert_metadata_t* metaItem = (dap_cert_metadata_t*)metaListItem->data;
        if(metaItem && metaItem->key)
        {
            std::string key(metaItem->key);
            std::string value;
            
            switch(metaItem->type)
            {
                case DAP_CERT_META_STRING:
                    value = std::string((char*)metaItem->value, metaItem->length);
                    break;
                case DAP_CERT_META_BOOL:
                    value = *((bool*)metaItem->value) ? "true" : "false";
                    break;
                case DAP_CERT_META_INT:
                    value = std::to_string(*((int*)metaItem->value));
                    break;
                case DAP_CERT_META_DATETIME:
                    value = std::to_string(*((time_t*)metaItem->value));
                    break;
                case DAP_CERT_META_DATETIME_PERIOD:
                    value = std::to_string(*((time_t*)metaItem->value));
                    break;
                default:
                    value = "[binary data]";
                    break;
            }
            
            metadata[key] = value;
        }
        metaListItem = metaListItem->next;
    }
    
    dap_list_free(metaList);
    return metadata;
}

bool DapCertificateInterface::verifySignature(const uint8_t* a_signBytes, size_t a_signSize,
                                              const void* a_data, size_t a_dataSize,
                                              const std::string& a_expectedPKeyHash)
{
    if(!a_signBytes || a_signSize < sizeof(dap_sign_t) || !a_data || !a_dataSize || a_expectedPKeyHash.empty())
    {
        return false;
    }
    
    // Validate sign structure size
    dap_sign_t* l_sign = (dap_sign_t*)a_signBytes;
    if(dap_sign_verify_size(l_sign, a_signSize))
    {
        return false;
    }
    
    // Verify cryptographic signature
    int l_verifyResult = dap_sign_verify(l_sign, a_data, a_dataSize);
    if(l_verifyResult != 0)
    {
        return false;
    }
    
    // Extract public key hash from signature and compare with expected
    dap_chain_hash_fast_t l_pkeyHash = {0};
    if(!dap_sign_get_pkey_hash(l_sign, &l_pkeyHash))
    {
        return false;
    }
    
    // Convert hash to string for comparison
    char* l_hashStr = dap_chain_hash_fast_to_str_new(&l_pkeyHash);
    if(!l_hashStr)
    {
        return false;
    }
    
    bool l_result = (a_expectedPKeyHash == l_hashStr);
    DAP_DELETE(l_hashStr);
    
    return l_result;
}
