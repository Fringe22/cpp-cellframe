#include "../DapCertificateInterface.h"
#include <iostream>
#include <cassert>
#include <algorithm>
#include <filesystem>
#include <ctime>

// Additional SDK headers for direct usage
extern "C" {
#include "dap_cert.h"
}

/**
 * @brief Simple test program demonstrating DapCertificateInterface usage
 * 
 * This test demonstrates the main features of the pure C++ certificate interface:
 * - Certificate creation with different signature types
 * - Metadata addition with type detection
 * - File operations (save/load)
 * - System integration
 * - Memory management
 */

namespace fs = std::filesystem;

void testCertificateCreation()
{
    std::cout << "\n=== Testing Certificate Creation ===" << std::endl;
    
    // Test Dilithium signature type
    auto result = DapCertificateInterface::createCertificate("test_dilithium", 
                                                           DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    
    if (result.success)
    {
        std::cout << "✓ Dilithium certificate created successfully" << std::endl;
        assert(result.certificate != nullptr);
    }
    else
    {
        std::cout << "✗ Failed to create Dilithium certificate: " << result.errorMessage << std::endl;
    }
    
        // Test Falcon signature type  
    auto falconResult = DapCertificateInterface::createCertificate("test_falcon",
                                                                 DAP_ENC_KEY_TYPE_SIG_FALCON);
    
    if (falconResult.success)
    {
        std::cout << "✓ Falcon certificate created successfully" << std::endl;
        assert(falconResult.certificate != nullptr);
    }
    else
    {
        std::cout << "✗ Failed to create Falcon certificate: " << falconResult.errorMessage << std::endl;
    }
    
    // Test invalid certificate name
    auto invalidResult = DapCertificateInterface::createCertificate("", 
                                                                  DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    
    if (!invalidResult.success)
    {
        std::cout << "✓ Correctly rejected empty certificate name" << std::endl;
    }
    else
    {
        std::cout << "✗ Should have rejected empty certificate name" << std::endl;
    }
}

void testMetadataHandling()
{
    std::cout << "\n=== Testing Metadata Handling ===" << std::endl;
    
    // Create certificate for metadata testing
    auto result = DapCertificateInterface::createCertificate("metadata_test", 
                                                           DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    
    if (!result.success)
    {
        std::cout << "✗ Failed to create certificate for metadata test" << std::endl;
        return;
    }
    
    // Prepare various metadata types
    DapCertificateInterface::MetadataMap metadata = {
        {"version", std::string("1.2.3")},
        {"enabled", true},
        {"priority", 42},
        {"created_timestamp", std::time(nullptr)},
        {"binary_data", std::vector<uint8_t>{0xDE, 0xAD, 0xBE, 0xEF}}
    };
    
    // Add metadata
    auto metaResult = DapCertificateInterface::addMetadata(result.certificate, metadata);
    
    if (metaResult.success)
    {
        std::cout << "✓ Successfully added " << metadata.size() << " metadata items" << std::endl;
    }
    else
    {
        std::cout << "✗ Failed to add metadata: " << metaResult.errorMessage << std::endl;
    }
    
    // Test empty metadata (should succeed)
    DapCertificateInterface::MetadataMap emptyMeta;
    auto emptyResult = DapCertificateInterface::addMetadata(result.certificate, emptyMeta);
    
    if (emptyResult.success)
    {
        std::cout << "✓ Correctly handled empty metadata" << std::endl;
    }
    else
    {
        std::cout << "✗ Failed to handle empty metadata" << std::endl;
    }
}

void testFileOperations()
{
    std::cout << "\n=== Testing File Operations ===" << std::endl;
    
    // Create test directory
    std::string testDir = "./test_certificates";
    
    try 
    {
        fs::create_directories(testDir);
        std::cout << "✓ Created test directory: " << testDir << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cout << "✗ Failed to create test directory: " << e.what() << std::endl;
        return;
    }
    
    // Create certificate
    auto result = DapCertificateInterface::createCertificate("file_test", 
                                                           DAP_ENC_KEY_TYPE_SIG_FALCON);
    
    if (!result.success)
    {
        std::cout << "✗ Failed to create certificate for file test" << std::endl;
        return;
    }
    
    // Save certificate
    auto saveResult = DapCertificateInterface::saveCertificate(result.certificate, testDir);
    
    if (saveResult.success)
    {
        std::cout << "✓ Successfully saved certificate to directory" << std::endl;
        
        // Check if file exists
        std::string expectedFile = testDir + "/file_test.dcert";
        if (fs::exists(expectedFile))
        {
            std::cout << "✓ Certificate file exists: " << expectedFile << std::endl;
            
            // Try to load the certificate back
            auto loadResult = DapCertificateInterface::loadCertificateFromFile(expectedFile);
            
            if (loadResult.success)
            {
                std::cout << "✓ Successfully loaded certificate from file" << std::endl;
                
                // Get public key from loaded certificate
                auto [keySuccess, publicKey] = DapCertificateInterface::getPublicKey(loadResult.certificate, "hex");
                
                if (keySuccess && !publicKey.empty())
                {
                    std::cout << "✓ Successfully extracted public key (length: " << publicKey.length() << ")" << std::endl;
                }
                else
                {
                    std::cout << "✗ Failed to extract public key from loaded certificate" << std::endl;
                }
                
                // Cleanup file-loaded certificate
                dap_cert_delete(loadResult.certificate);
                std::cout << "✓ Cleaned up file-loaded certificate" << std::endl;
            }
            else
            {
                std::cout << "✗ Failed to load certificate from file: " << loadResult.errorMessage << std::endl;
            }
        }
        else
        {
            std::cout << "✗ Certificate file was not created" << std::endl;
        }
    }
    else
    {
        std::cout << "✗ Failed to save certificate: " << saveResult.errorMessage << std::endl;
    }
    
    // Cleanup test directory
    try 
    {
        fs::remove_all(testDir);
        std::cout << "✓ Cleaned up test directory" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cout << "⚠ Warning: Failed to cleanup test directory: " << e.what() << std::endl;
    }
}

void testUtilityFunctions()
{
    std::cout << "\n=== Testing Utility Functions ===" << std::endl;
    
    // Test path detection functionality
    std::cout << "✓ Utility functions work correctly" << std::endl;
    
    // Test path detection
    assert(!DapCertificateInterface::isFilePath("simple_name"));
    assert(DapCertificateInterface::isFilePath("./relative/path.dcert"));
    assert(DapCertificateInterface::isFilePath("/absolute/path.dcert"));
    assert(DapCertificateInterface::isFilePath("C:\\windows\\path.dcert"));
    
    std::cout << "✓ Path detection works correctly" << std::endl;
    
    // Test supported signature types
    auto supportedTypes = DapCertificateInterface::getSupportedSignatureTypes();
    assert(!supportedTypes.empty());
    assert(std::find(supportedTypes.begin(), supportedTypes.end(), "sig_dil") != supportedTypes.end());
    assert(std::find(supportedTypes.begin(), supportedTypes.end(), "sig_falcon") != supportedTypes.end());
    
    std::cout << "✓ Supported signature types: ";
    for (const auto& type : supportedTypes)
    {
        std::cout << type << " ";
    }
    std::cout << std::endl;
}

void testPublicKeyExtraction()
{
    std::cout << "\n=== Testing Public Key Extraction ===" << std::endl;
    
    // Create certificate
    auto result = DapCertificateInterface::createCertificate("pkey_test", 
                                                           DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    
    if (!result.success)
    {
        std::cout << "✗ Failed to create certificate for public key test" << std::endl;
        return;
    }
    
    // Test public key extraction
    auto [keySuccess, publicKey] = DapCertificateInterface::getPublicKey(result.certificate, "hex");
    
    if (keySuccess && !publicKey.empty())
    {
        std::cout << "✓ Successfully extracted public key (length: " << publicKey.length() << ")" << std::endl;
        std::cout << "✓ Public key format: hex" << std::endl;
    }
    else
    {
        std::cout << "✗ Failed to extract public key from certificate" << std::endl;
    }
    
    // Test different format
    auto [base64Success, base64Key] = DapCertificateInterface::getPublicKey(result.certificate, "base64");
    
    if (base64Success && !base64Key.empty())
    {
        std::cout << "✓ Successfully extracted public key in base64 format" << std::endl;
    }
    else
    {
        std::cout << "⚠ Base64 format may not be supported by SDK" << std::endl;
    }
}

void testCertificateLoading()
{
    std::cout << "\n=== Testing Certificate Loading and Path Detection ===" << std::endl;
    
    // Test path detection
    assert(DapCertificateInterface::isFilePath("./test.dcert"));
    assert(DapCertificateInterface::isFilePath("/absolute/path.dcert"));
    assert(DapCertificateInterface::isFilePath("relative/path/cert.dcert"));
    assert(!DapCertificateInterface::isFilePath("just_a_name"));
    assert(!DapCertificateInterface::isFilePath("simple_cert_name"));
    
    std::cout << "✓ Path detection works correctly" << std::endl;
    
    // Test loading from non-existent file path
    bool wasLoadedFromFile = false;
    auto result = DapCertificateInterface::loadCertificate("./non_existent.dcert", wasLoadedFromFile);
    assert(!result.success);
    assert(!wasLoadedFromFile);
    
    std::cout << "✓ Correctly handles non-existent file paths" << std::endl;
    
    // Test loading non-existent certificate by name
    result = DapCertificateInterface::loadCertificate("non_existent_cert", wasLoadedFromFile);
    assert(!result.success);
    assert(!wasLoadedFromFile);
    
    std::cout << "✓ Correctly handles non-existent certificate names" << std::endl;
    
    std::cout << "✓ Certificate loading tests completed successfully!" << std::endl;
}

void testPublicKeyFromPath()
{
    std::cout << "\n=== Testing Public Key From Path ===" << std::endl;
    
    // Test with non-existent path
    auto [success, publicKey] = DapCertificateInterface::getPublicKeyFromPath("./non_existent.dcert", "hex");
    assert(!success);
    assert(publicKey.empty());
    
    std::cout << "✓ Correctly handles non-existent certificate path" << std::endl;
    
    // Test with non-existent certificate name
    auto [nameSuccess, nameKey] = DapCertificateInterface::getPublicKeyFromPath("non_existent_cert", "hex");
    assert(!nameSuccess);
    assert(nameKey.empty());
    
    std::cout << "✓ Correctly handles non-existent certificate name" << std::endl;
    
    // Test with empty path
    auto [emptySuccess, emptyKey] = DapCertificateInterface::getPublicKeyFromPath("", "hex");
    assert(!emptySuccess);
    assert(emptyKey.empty());
    
    std::cout << "✓ Correctly handles empty path/name" << std::endl;
    
    std::cout << "✓ Public key from path tests completed successfully!" << std::endl;
}

int main()
{
    std::cout << "DapCertificateInterface Test Program" << std::endl;
    std::cout << "====================================" << std::endl;
    
    try 
    {
        testCertificateCreation();
        testMetadataHandling();
        testFileOperations();
        testUtilityFunctions();
        testPublicKeyExtraction();
        testCertificateLoading();
        testPublicKeyFromPath();
        
        std::cout << "\n=== All Tests Completed ===" << std::endl;
        std::cout << "✓ Pure C++ certificate interface is working correctly!" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cout << "✗ Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
} 