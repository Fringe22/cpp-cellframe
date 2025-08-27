#include "test_DapCertificateInterface.h"
#include <QDebug>
#include <QFileInfo>
#include <QDir>
#include <QStandardPaths>

// Additional SDK headers for direct usage
extern "C" {
#include "dap_cert.h"
}

void TestDapCertificateInterface::testCertificateCreation()
{
    qDebug() << "Testing certificate creation with Dilithium...";
    
    auto result = DapCertificateInterface::createCertificate("test_dil_cert", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    
    QVERIFY(result.success);
    QVERIFY(result.certificate != nullptr);
    QVERIFY(result.errorMessage.empty());
    
    qDebug() << "Testing certificate creation with Falcon...";
    
    auto result2 = DapCertificateInterface::createCertificate("test_falcon_cert", DAP_ENC_KEY_TYPE_SIG_FALCON);
    
    QVERIFY(result2.success);
    QVERIFY(result2.certificate != nullptr);
    QVERIFY(result2.errorMessage.empty());
}

void TestDapCertificateInterface::testCertificateCreationWithInvalidKeyType()
{
    qDebug() << "Testing certificate creation with invalid key type...";
    
    auto result = DapCertificateInterface::createCertificate("test_invalid_cert", DAP_ENC_KEY_TYPE_INVALID);
    
    QVERIFY(!result.success);
    QVERIFY(result.certificate == nullptr);
    QVERIFY(!result.errorMessage.empty());
}

void TestDapCertificateInterface::testMetadataAddition()
{
    qDebug() << "Testing basic metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_meta_cert", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    metadata["string_field"] = std::string("test_value");
    metadata["bool_field"] = true;
    metadata["int_field"] = 42;
    metadata["time_field"] = static_cast<std::time_t>(1640995200); // 2022-01-01 00:00:00 UTC
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
    QVERIFY(result.errorMessage.empty());
}

void TestDapCertificateInterface::testMetadataAdditionWithStringType()
{
    qDebug() << "Testing string metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_str_meta", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    metadata["name"] = std::string("Test Certificate");
    metadata["description"] = std::string("A test certificate for unit testing");
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
}

void TestDapCertificateInterface::testMetadataAdditionWithBoolType()
{
    qDebug() << "Testing bool metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_bool_meta", DAP_ENC_KEY_TYPE_SIG_FALCON);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    metadata["is_active"] = true;
    metadata["is_test"] = false;
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
}

void TestDapCertificateInterface::testMetadataAdditionWithIntType()
{
    qDebug() << "Testing int metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_int_meta", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    metadata["version"] = 1;
    metadata["priority"] = 100;
    metadata["timeout"] = -1;
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
}

void TestDapCertificateInterface::testMetadataAdditionWithDatetimeType()
{
    qDebug() << "Testing datetime metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_time_meta", DAP_ENC_KEY_TYPE_SIG_FALCON);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    metadata["created_at"] = static_cast<std::time_t>(1640995200); // 2022-01-01 00:00:00 UTC
    metadata["expires_at"] = static_cast<std::time_t>(1672531200); // 2023-01-01 00:00:00 UTC
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
}

void TestDapCertificateInterface::testMetadataAdditionWithBinaryType()
{
    qDebug() << "Testing binary metadata addition...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_bin_meta", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    DapCertificateInterface::MetadataMap metadata;
    std::vector<uint8_t> binaryData = {0x01, 0x02, 0x03, 0x04, 0xFF};
    metadata["binary_field"] = binaryData;
    
    auto result = DapCertificateInterface::addMetadata(certResult.certificate, metadata);
    
    QVERIFY(result.success);
}

void TestDapCertificateInterface::testFileOperations()
{
    qDebug() << "Testing file save operations...";
    
    // Create temporary directory for testing
    m_tempDir = new QTemporaryDir();
    QVERIFY(m_tempDir->isValid());
    
    auto certResult = DapCertificateInterface::createCertificate("test_file_cert", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    std::string tempPath = m_tempDir->path().toStdString();
    auto saveResult = DapCertificateInterface::saveCertificate(certResult.certificate, tempPath);
    
    QVERIFY(saveResult.success);
    QVERIFY(saveResult.errorMessage.empty());
    
    // Verify file exists
    QString certFilePath = m_tempDir->path() + "/test_file_cert.dcert";
    QFileInfo fileInfo(certFilePath);
    QVERIFY(fileInfo.exists());
    QVERIFY(fileInfo.size() > 0);
    
    delete m_tempDir;
    m_tempDir = nullptr;
}

void TestDapCertificateInterface::testSaveCertificateToInvalidPath()
{
    qDebug() << "Testing save to invalid path...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_invalid_save", DAP_ENC_KEY_TYPE_SIG_FALCON);
    QVERIFY(certResult.success);
    
    std::string invalidPath = "/invalid/nonexistent/path";
    auto saveResult = DapCertificateInterface::saveCertificate(certResult.certificate, invalidPath);
    
    QVERIFY(!saveResult.success);
    QVERIFY(!saveResult.errorMessage.empty());
}

void TestDapCertificateInterface::testLoadCertificateFromFile()
{
    qDebug() << "Testing certificate loading from file...";
    
    // Create and save a test certificate first
    m_tempDir = new QTemporaryDir();
    QVERIFY(m_tempDir->isValid());
    
    auto certResult = DapCertificateInterface::createCertificate("test_load_cert", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    std::string tempPath = m_tempDir->path().toStdString();
    auto saveResult = DapCertificateInterface::saveCertificate(certResult.certificate, tempPath);
    QVERIFY(saveResult.success);
    
    // Now test loading
    QString certFilePath = m_tempDir->path() + "/test_load_cert.dcert";
    auto loadResult = DapCertificateInterface::loadCertificate(certFilePath.toStdString());
    
    QVERIFY(loadResult.success);
    QVERIFY(loadResult.certificate != nullptr);
    QVERIFY(loadResult.errorMessage.empty());
    
    // Cleanup loaded certificate (since it's always from file now)
    if(loadResult.certificate) {
        dap_cert_delete(loadResult.certificate);
    }
    
    delete m_tempDir;
    m_tempDir = nullptr;
}

void TestDapCertificateInterface::testLoadCertificateFromSystem()
{
    qDebug() << "Testing certificate loading from system (by name)...";
    
    // This test may fail if no system certificates are available
    // We'll test with a non-existent name to verify error handling
    auto loadResult = DapCertificateInterface::loadCertificate("nonexistent_cert");
    
    QVERIFY(!loadResult.success);
    QVERIFY(loadResult.certificate == nullptr);
    QVERIFY(!loadResult.errorMessage.empty());
}

void TestDapCertificateInterface::testPublicKeyExtraction()
{
    qDebug() << "Testing public key extraction...";
    
    auto certResult = DapCertificateInterface::createCertificate("test_pubkey_cert", DAP_ENC_KEY_TYPE_SIG_DILITHIUM);
    QVERIFY(certResult.success);
    
    char* pubKeyStr = dap_cert_get_pkey_str(certResult.certificate, "hex");
    QVERIFY(pubKeyStr != nullptr);
    QVERIFY(strlen(pubKeyStr) > 0);
    
    qDebug() << "Public key extracted successfully, length:" << strlen(pubKeyStr);
    
    DAP_DELETE(pubKeyStr);
}

void TestDapCertificateInterface::testPublicKeyFromPath()
{
    qDebug() << "Testing public key extraction from path...";
    
    // Create and save a test certificate first
    m_tempDir = new QTemporaryDir();
    QVERIFY(m_tempDir->isValid());
    
    auto certResult = DapCertificateInterface::createCertificate("test_pubkey_path", DAP_ENC_KEY_TYPE_SIG_FALCON);
    QVERIFY(certResult.success);
    
    std::string tempPath = m_tempDir->path().toStdString();
    auto saveResult = DapCertificateInterface::saveCertificate(certResult.certificate, tempPath);
    QVERIFY(saveResult.success);
    
    // Test public key extraction from file path
    QString certFilePath = m_tempDir->path() + "/test_pubkey_path.dcert";
    auto pubKeyResult = DapCertificateInterface::getPublicKeyFromPath(certFilePath.toStdString());
    
    QVERIFY(pubKeyResult.first); // Success flag
    QVERIFY(!pubKeyResult.second.empty()); // Public key string not empty
    
    qDebug() << "Public key from path extracted successfully, length:" << pubKeyResult.second.length();
    
    delete m_tempDir;
    m_tempDir = nullptr;
}

void TestDapCertificateInterface::testPublicKeyFromInvalidPath()
{
    qDebug() << "Testing public key extraction from invalid path...";
    
    auto pubKeyResult = DapCertificateInterface::getPublicKeyFromPath("/invalid/path/cert.dcert");
    
    QVERIFY(!pubKeyResult.first); // Should fail
    QVERIFY(pubKeyResult.second.empty()); // No public key returned
}

void TestDapCertificateInterface::testPathDetection()
{
    qDebug() << "Testing path detection utility...";
    
    // Test relative paths
    QVERIFY(DapCertificateInterface::isFilePath("./cert.dcert"));
    QVERIFY(DapCertificateInterface::isFilePath("../certs/test.dcert"));
    QVERIFY(DapCertificateInterface::isFilePath("folder/cert.dcert"));
    
    // Test absolute paths
    QVERIFY(DapCertificateInterface::isFilePath("/home/user/cert.dcert"));
    QVERIFY(DapCertificateInterface::isFilePath("/tmp/test.dcert"));
    
    // Test non-path strings (certificate names)
    QVERIFY(!DapCertificateInterface::isFilePath("cert_name"));
    QVERIFY(!DapCertificateInterface::isFilePath("my_certificate"));
    QVERIFY(!DapCertificateInterface::isFilePath("test123"));
}

void TestDapCertificateInterface::testIsFilePath()
{
    qDebug() << "Testing isFilePath function...";
    
    // True cases: actual file paths with path separators or supported extensions
    QVERIFY(DapCertificateInterface::isFilePath("cert.dcert"));     // .dcert extension
    QVERIFY(DapCertificateInterface::isFilePath("test.cert"));      // .cert extension  
    QVERIFY(DapCertificateInterface::isFilePath("path/to/file"));   // contains /
    QVERIFY(DapCertificateInterface::isFilePath("./relative"));     // starts with ./
    QVERIFY(DapCertificateInterface::isFilePath("../parent"));      // starts with ../
    QVERIFY(DapCertificateInterface::isFilePath("/absolute/path")); // starts with /
    QVERIFY(DapCertificateInterface::isFilePath("folder\\file"));   // contains \ (Windows)
    
    // False cases: simple names without path indicators
    QVERIFY(!DapCertificateInterface::isFilePath("simple_name"));
    QVERIFY(!DapCertificateInterface::isFilePath("certificate123"));
    QVERIFY(!DapCertificateInterface::isFilePath("test.pem"));      // .pem not supported extension
    QVERIFY(!DapCertificateInterface::isFilePath("key.key"));       // .key not supported extension
    QVERIFY(!DapCertificateInterface::isFilePath("my_cert"));
}

QString TestDapCertificateInterface::createTemporaryTestFile()
{
    if(!m_tempDir) {
        m_tempDir = new QTemporaryDir();
    }
    
    return m_tempDir->path() + "/test_cert.dcert";
}

void TestDapCertificateInterface::cleanupTestFiles()
{
    if(m_tempDir) {
        delete m_tempDir;
        m_tempDir = nullptr;
    }
}

QTEST_MAIN(TestDapCertificateInterface)
#include "test_DapCertificateInterface.moc" 