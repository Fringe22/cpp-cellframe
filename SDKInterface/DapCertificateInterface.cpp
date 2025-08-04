#include "DapCertificateInterface.h"

#include <iostream>
#include <algorithm>
#include <filesystem>
#include <fstream>

// Include SDK headers
extern "C" {
#include "dap_cert.h"
#include "dap_cert_file.h"
#include "dap_enc_key.h"
#include "dap_common.h"
}

namespace fs = std::filesystem;

// Static method implementations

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
    
    // Create certificate in memory using SDK function
    dap_cert_t* cert = dap_cert_generate_mem(certName.c_str(), keyType);
    if(!cert)
    {
        return CertificateResult(false, "Failed to generate certificate in memory");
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
        return OperationResult(true, ""); // No metadata to add is not an error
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



DapCertificateInterface::CertificateResult 
DapCertificateInterface::loadCertificateFromFile(const std::string& filePath)
{
    if(filePath.empty())
    {
        return CertificateResult(false, "File path is empty");
    }
    
    // Check if file exists
    if(!fs::exists(filePath))
    {
        return CertificateResult(false, "Certificate file does not exist");
    }
    
    // Load certificate from file using SDK function
    dap_cert_t* cert = dap_cert_file_load(filePath.c_str());
    if(!cert)
    {
        return CertificateResult(false, "Failed to load certificate from file");
    }
    
    return CertificateResult(true, "", cert);
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::findCertificateByName(const std::string& certName)
{
    if(certName.empty())
    {
        return CertificateResult(false, "Certificate name is empty");
    }
    
    // Find certificate by name in system using SDK function
    dap_cert_t* cert = dap_cert_find_by_name(certName.c_str());
    if(!cert)
    {
        return CertificateResult(false, "Certificate not found by name: " + certName);
    }
    
    return CertificateResult(true, "", cert);
}

DapCertificateInterface::CertificateResult 
DapCertificateInterface::loadCertificate(const std::string& certPathOrName, bool& wasLoadedFromFile)
{
    wasLoadedFromFile = false;
    
    if(certPathOrName.empty())
    {
        return CertificateResult(false, "Certificate path or name is empty");
    }
    
    if(isFilePath(certPathOrName))
    {
        // Load certificate from file
        auto result = loadCertificateFromFile(certPathOrName);
        if(result.success)
        {
            wasLoadedFromFile = true;
        }
        return result;
    }
    else
    {
        // Find certificate by name in system
        return findCertificateByName(certPathOrName);
    }
}

std::pair<bool, std::string> 
DapCertificateInterface::getPublicKey(dap_cert_t* cert, const std::string& format)
{
    if(!cert)
    {
        return {false, ""};
    }
    
    // Get public key string using SDK function
    char* pkeyStr = dap_cert_get_pkey_str(cert, format.c_str());
    if(!pkeyStr)
    {
        return {false, ""};
    }
    
    std::string result(pkeyStr);
    
    // Free memory allocated by SDK
    DAP_DELETE(pkeyStr);
    
    return {true, result};
}

std::pair<bool, std::string> 
DapCertificateInterface::getPublicKeyFromPath(const std::string& certPathOrName, const std::string& format)
{
    bool wasLoadedFromFile = false;
    
    // Load certificate from file or find by name
    auto certResult = loadCertificate(certPathOrName, wasLoadedFromFile);
    if(!certResult.success)
    {
        return {false, ""};
    }
    
    // Get public key from certificate
    auto keyResult = getPublicKey(certResult.certificate, format);
    
    // Clean up certificate if it was loaded from file
    if(wasLoadedFromFile && certResult.certificate)
    {
        // Only delete certificates that were loaded from files
        // System certificates are managed by the SDK
        dap_cert_delete(certResult.certificate);
    }
    
    return keyResult;
}

bool DapCertificateInterface::isFilePath(const std::string& input)
{
    // Check if input looks like a file path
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
    
    // Use std::visit to handle variant types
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
    
    // Check for invalid characters (similar to Qt implementation)
    if(certName.find("..") != std::string::npos)
    {
        return false;
    }
    
    // Check for other invalid characters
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
        
        // Check if directory exists or can be created
        if(fs::exists(path))
        {
            return fs::is_directory(path);
        }
        else
        {
            // Try to create directory if it doesn't exist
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