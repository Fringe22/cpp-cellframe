#pragma once

#include <QObject>
#include <QTest>
#include <QString>
#include <QTemporaryDir>
#include "DapCertificateInterface.h"

/**
 * @brief Qt Test class for DapCertificateInterface
 * 
 * This class provides comprehensive unit tests for the pure C++ certificate interface
 * using the Qt Test framework for better integration with the project ecosystem.
 */
class TestDapCertificateInterface : public QObject
{
    Q_OBJECT

private slots:
    // Certificate creation tests
    void testCertificateCreation();
    void testCertificateCreationWithInvalidKeyType();
    
    // Metadata management tests
    void testMetadataAddition();
    void testMetadataAdditionWithStringType();
    void testMetadataAdditionWithBoolType();
    void testMetadataAdditionWithIntType();
    void testMetadataAdditionWithDatetimeType();
    void testMetadataAdditionWithBinaryType();
    
    // File operations tests
    void testFileOperations();
    void testSaveCertificateToInvalidPath();
    void testLoadCertificateFromFile();
    void testLoadCertificateFromSystem();
    
    // Public key extraction tests
    void testPublicKeyExtraction();
    void testPublicKeyFromPath();
    void testPublicKeyFromInvalidPath();
    
    // Utility function tests
    void testPathDetection();
    void testIsFilePath();

private:
    // Helper methods for test setup
    QString createTemporaryTestFile();
    void cleanupTestFiles();
    
    // Test data
    QTemporaryDir *m_tempDir;
    QString m_testCertPath;
}; 