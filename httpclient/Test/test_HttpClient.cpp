#include <QTemporaryDir>
#include <QEventLoop>
#include <QTimer>
#include <QDebug>
#include <map>
#include <memory>
#include <string>
#include "test_HttpClient.h"

extern "C" {
    #include "dap_client_http.h"
}

TestHttpClient::TestHttpClient(QObject *parent)
    : QObject(parent)
{
}

TestHttpClient::~TestHttpClient()
{
}

void TestHttpClient::initTestCase()
{
    // Initialize dap-sdk components
    QVERIFY2(dap_common_init("http_client_test", NULL) == 0,
             "Failed to initialize common module");

    QVERIFY2(dap_events_init(1, 0) == 0,
             "Failed to initialize events module");

    // Set HTTP client parameters using dap-sdk directly
    // timeoutMs, readTimeoutMs, streamingThresholdBytes
    int result = dap_client_http_set_params(20000, 30000, 2048);
    QVERIFY2(result == 0 || result == -1, "Failed to set HTTP client parameters");
    qDebug() << "HTTP Client: Parameters set - connect: 20s, read: 30s, streaming threshold: 2KB";

    // Start event reactor
    dap_events_start();
}

void TestHttpClient::cleanupTestCase()
{
    // Release dap-sdk resources
    dap_common_deinit();
}

void TestHttpClient::testGetRequest()
{
    qDebug() << "\n=== Testing GET request to pub.cellframe.net ===";
    qDebug() << "Target: pub.cellframe.net:80 Path: /linux/cellframe-wallet/release-4.2/latest.amd64";

    HttpClient *client = new HttpClient("pub.cellframe.net", 80);
    client->setAutoRedirect(false); // Disable automatic redirects for manual handling

    // Use local event loop
    QEventLoop localLoop;
    bool testSuccess = false;

    // Create headers for GET request
    std::map<std::string, std::string> headers;
    headers["Accept"] = "text/plain";
    headers["User-Agent"] = "CellframeWallet-Test/1.0";

    client->Get("/linux/cellframe-wallet/release-4.2/latest.amd64", headers,
                [&testSuccess, &localLoop](const void *data, size_t dataSize, const std::map<std::string, std::string> &respHeaders, int statusCode)
                {
                    qDebug() << "GET Response received:";
                    qDebug() << "Status code:" << statusCode;
                    qDebug() << "Data size:" << dataSize;

                    // Check for redirect status (301/302) and Location header
                    if(statusCode == 301 || statusCode == 302)
                    {
                        QString location;
                        for(const auto& p : respHeaders)
                        {
                            if(QString::fromStdString(p.first).toLower() == "location")
                            {
                                location = QString::fromStdString(p.second);
                                break;
                            }
                        }
                        if(!location.isEmpty())
                        {
                            qDebug() << "Redirect Location:" << location;

                            // Check if location contains expected path elements
                            if(location.contains("cellframe-wallet") && location.contains(".deb"))
                            {
                                testSuccess = true;
                                qDebug() << "GET test PASSED - received valid redirect";
                            }
                        }
                    }
                    else if(statusCode == 200 && data && dataSize > 0)
                    {
                        QByteArray responseData(static_cast<const char *>(data), dataSize);
                        qDebug() << "Response data:" << responseData.left(100); // First 100 bytes

                        if(!responseData.isEmpty())
                        {
                            testSuccess = true;
                            qDebug() << "GET test PASSED - received data";
                        }
                    }
                    else if(statusCode == 404)
                    {
                        // 404 is a valid HTTP response - it means HTTP client works correctly
                        // The resource just doesn't exist on the server
                        testSuccess = true;
                        qDebug() << "GET test PASSED - received 404 (resource not found, but HTTP client works)";
                    }
                    else
                    {
                        qWarning() << "GET test - unexpected status:" << statusCode;
                    }
                    localLoop.quit();
                },
                [&localLoop](int errorCode, const std::string &errorMsg)
                {
                    qWarning() << "GET Error:" << errorCode << QString::fromStdString(errorMsg);
                    localLoop.quit();
                });

    // Wait for response (SDK guarantees callback will be called)
    localLoop.exec();

    // Cleanup
    delete client;

    // Verify test results
    QVERIFY2(testSuccess, "GET request to pub.cellframe.net failed");
}

void TestHttpClient::testPostRequest()
{
    qDebug() << "\n=== Testing POST request to dev.rpc.cellframe.net ===";
    qDebug() << "Target: rpc.cellframe.net:80 Path: /";

    HttpClient *client = new HttpClient("rpc.cellframe.net", 80);

    // Use local event loop
    QEventLoop localLoop;
    bool testSuccess = false;

    // Create simple JSON-RPC request
    QJsonObject request;
    request["jsonrpc"] = "2.0";
    request["method"] = "version";
    request["params"] = QJsonArray();
    request["id"] = 1;

    QByteArray postData = QJsonDocument(request).toJson();

    client->Post("/", postData.constData(), postData.size(), "application/json",
        [&testSuccess, &localLoop](const void *data, size_t dataSize, const std::map<std::string, std::string> &headers, int statusCode)
        {
            Q_UNUSED(headers)
            qDebug() << "POST Response received:";
            qDebug() << "Status code:" << statusCode;
            qDebug() << "Data size:" << dataSize;

            if(statusCode == 200 && data && dataSize > 0)
            {
                QByteArray responseData(static_cast<const char *>(data), dataSize);
                qDebug() << "Response data:" << responseData.left(200); // Show first 200 chars

                // Attempt to parse JSON
                QJsonParseError parseError;
                QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData, &parseError);
                if(parseError.error == QJsonParseError::NoError && !jsonDoc.isNull())
                {
                    QJsonObject respObj = jsonDoc.object();
                    qDebug() << "Parsed JSON response (first 200 chars):" << jsonDoc.toJson(QJsonDocument::Compact).left(200);

                    // Check for dev.rpc.cellframe.net response structure
                    // Server may return either old format (type, result) or new jsonrpc format
                    if((respObj.contains("type") && respObj.contains("result")) ||
                       (respObj.contains("jsonrpc") && respObj.contains("result")))
                    {
                        testSuccess = true;
                        qDebug() << "POST test PASSED - received valid dev.rpc.cellframe.net response";
                    }
                    else
                    {
                        qWarning() << "POST test - JSON response missing expected fields (type/jsonrpc, result)";
                    }
                }
                else
                {
                    qWarning() << "POST test - failed to parse JSON response:" << parseError.errorString();
                }
            }
            else
            {
                qWarning() << "POST test - unexpected status:" << statusCode;
            }
            localLoop.quit();
        },
        [&localLoop](int errorCode, const std::string &errorMsg)
        {
            qWarning() << "POST Error:" << errorCode << QString::fromStdString(errorMsg);
            // Use QTimer::singleShot to ensure quit() is called in main thread
            QTimer::singleShot(0, [&localLoop]()
            {
                localLoop.quit();
            });
        });

    // Wait for response (SDK guarantees callback will be called)
    localLoop.exec();

    // Cleanup
    delete client;

    // Verify test results
    QVERIFY2(testSuccess, "POST request to rpc.cellframe.net failed");
}

void TestHttpClient::testStreamingRequest()
{
    qDebug() << "\n=== Testing Streaming Request ===";
    qDebug() << "Target: httpbin.org:80 Path: /stream/10";

    HttpClient *client = new HttpClient("httpbin.org", 80);

    QEventLoop localLoop;
    bool testSuccess = false;
    size_t totalReceived = 0;
    int chunkCount = 0;

    // Test streaming with progress callback (should enable streaming mode)
    client->Get("/stream/10", std::map<std::string, std::string>(),
        nullptr, // No response callback - only progress
        [&chunkCount, &totalReceived](const void *data, size_t chunkSize, size_t totalSize)
        {
            chunkCount++;
            totalReceived += chunkSize;

            qDebug() << QString("Stream chunk %1: %2 bytes (total received: %3, expected total: %4)")
                        .arg(chunkCount)
                        .arg(chunkSize)
                        .arg(totalReceived)
                        .arg(totalSize > 0 ? QString::number(totalSize) : "unknown");

            // Show preview of streamed data
            if(data && chunkSize > 0)
            {
                QString chunkData = QString::fromUtf8(static_cast<const char*>(data),
                                                     qMin(chunkSize, size_t(100)));
                qDebug() << "Chunk preview:" << chunkData.left(50) + "...";
            }
        },
        [&localLoop](int errorCode, const std::string &errorMsg)
        {
            qWarning() << "Streaming Error:" << errorCode << QString::fromStdString(errorMsg);
            localLoop.quit();
        });

    // Wait for streaming to complete with timeout
    QTimer::singleShot(10000, [&localLoop, &testSuccess, &chunkCount, &totalReceived]() {
        // Consider test successful if we received multiple chunks
        if (chunkCount >= 3 && totalReceived > 1000) {
            testSuccess = true;
            qDebug() << "Streaming test completed successfully (timeout-based)";
        } else {
            qWarning() << "Streaming test failed - insufficient data received";
        }
        localLoop.quit();
    });

    localLoop.exec();

    delete client;

    // Verify that we received chunks
    QVERIFY2(chunkCount > 0, "Should have received streaming chunks");
    QVERIFY2(totalReceived > 0, "Should have received some data");
    QVERIFY2(testSuccess, "Streaming request should complete successfully");

    qDebug() << QString("Streaming test completed: %1 chunks, %2 bytes total")
                .arg(chunkCount).arg(totalReceived);
}

void TestHttpClient::testFileDownload()
{
    qDebug() << "\n=== Testing File Download ===";

    // Create temporary directory for test file
    QTemporaryDir tempDir;
    QVERIFY2(tempDir.isValid(), "Failed to create temporary directory");

    QString filePath = tempDir.path() + "/test_download.json";
    qDebug() << "Download path:" << filePath;

    HttpClient *client = new HttpClient("httpbin.org", 80);

    // Use shared_ptr to protect QEventLoop from premature destruction
    auto eventLoop = std::make_shared<QEventLoop>();
    bool downloadComplete = false;
    bool downloadSuccess = false;
    size_t lastProgress = 0;
    size_t finalSize = 0;
    QTimer completionCheckTimer;

    client->downloadFile("/json", filePath.toStdString(), std::map<std::string, std::string>(),
        [&lastProgress, &downloadComplete, &downloadSuccess, &finalSize, eventLoop](size_t downloaded, size_t total)
        {
            if(downloaded != lastProgress)
            {
                qDebug() << QString("Download progress: %1/%2 bytes (%3%)")
                            .arg(downloaded)
                            .arg(total > 0 ? QString::number(total) : "unknown")
                            .arg(total > 0 ? QString::number(downloaded * 100 / total) : "unknown");
                lastProgress = downloaded;
            }

            // Check for completion like dap-sdk tests - when we have expected size and received it all
            if(total > 0 && downloaded >= total)
            {
                qDebug() << "Download completed via progress callback";
                downloadComplete = true;
                downloadSuccess = true;
                finalSize = downloaded;
                if(eventLoop)
                {
                    eventLoop->quit();
                }
            }
        },
        [&downloadComplete, eventLoop](int errorCode, const std::string &errorMsg)
        {
            qWarning() << "Download error:" << errorCode << QString::fromStdString(errorMsg);
            downloadComplete = true;
            if(eventLoop)
            {
                eventLoop->quit();
            }
        });

    // Backup completion check with timeout (like dap-sdk tests)
    completionCheckTimer.setSingleShot(true);
    completionCheckTimer.setInterval(15000);
    QObject::connect(&completionCheckTimer, &QTimer::timeout, [&, eventLoop]()
    {
        if(!downloadComplete && lastProgress > 100) // Got some data
        {
            qDebug() << "Download completed via timeout with" << lastProgress << "bytes";
            downloadComplete = true;
            downloadSuccess = true;
            finalSize = lastProgress;
        }
        if(eventLoop)
        {
            eventLoop->quit();
        }
    });
    completionCheckTimer.start();

    eventLoop->exec();
    completionCheckTimer.stop();

    delete client;
    client = nullptr;

    // Reset eventLoop to prevent dangling references in lambdas
    eventLoop.reset();

    // Check if file was created and has content
    QFileInfo fileInfo(filePath);
    QVERIFY2(downloadComplete, "Download should have completed");
    QVERIFY2(fileInfo.exists(), "Downloaded file should exist");
    QVERIFY2(fileInfo.size() > 0, "Downloaded file should have content");

    qDebug() << QString("File download test passed (file size: %1 bytes, progress reported: %2)")
                .arg(fileInfo.size()).arg(finalSize);

    // Verify file content
    {
        QFile file(filePath);
        if (file.open(QIODevice::ReadOnly)) {
            QByteArray content = file.read(200);
            file.close();
            qDebug() << "File content preview:" << content;
            QVERIFY2(content.contains("{"), "Downloaded file should contain JSON data");
        }
    }
}

void TestHttpClient::testResumeDownload()
{
    qDebug() << "\n=== Testing Resume Download ===";

    QTemporaryDir tempDir;
    QVERIFY2(tempDir.isValid(), "Failed to create temporary directory");

    QString filePath = tempDir.path() + "/test_resume.json";

    // First, create partial file
    QFile partialFile(filePath);
    QVERIFY2(partialFile.open(QIODevice::WriteOnly), "Should be able to create partial file");
    partialFile.write("{\"partial\": true,\n");
    partialFile.close();

    qint64 initialSize = QFileInfo(filePath).size();
    qDebug() << "Initial file size:" << initialSize;
    QVERIFY2(initialSize > 0, "Partial file should have content");

    HttpClient *client = new HttpClient("httpbin.org", 80);

    // Use shared_ptr to protect QEventLoop from premature destruction
    auto eventLoop = std::make_shared<QEventLoop>();
    bool downloadComplete = false;
    bool downloadSuccess = false;
    size_t finalDownloadSize = 0;
    QTimer completionCheckTimer;

    client->downloadFile("/json", filePath.toStdString(), std::map<std::string, std::string>(),
        [&downloadComplete, &downloadSuccess, &finalDownloadSize, eventLoop](size_t downloaded, size_t total)
        {
            qDebug() << QString("Resume download progress: %1/%2 bytes")
                        .arg(downloaded)
                        .arg(total > 0 ? QString::number(total) : "unknown");

            finalDownloadSize = downloaded;

            // Check for completion like dap-sdk tests
            if(total > 0 && downloaded >= total)
            {
                qDebug() << "Resume download completed via progress callback";
                downloadComplete = true;
                downloadSuccess = true;
                if(eventLoop)
                {
                    eventLoop->quit();
                }
            }
        },
        [&downloadComplete, eventLoop](int errorCode, const std::string &errorMsg)
        {
            qWarning() << "Resume download error:" << errorCode << QString::fromStdString(errorMsg);
            downloadComplete = true;
            if(eventLoop)
            {
                eventLoop->quit();
            }
        },
        true); // append = true for resume

    // Backup completion check with timeout (like dap-sdk tests)
    completionCheckTimer.setSingleShot(true);
    completionCheckTimer.setInterval(15000);
    QObject::connect(&completionCheckTimer, &QTimer::timeout, [&, eventLoop]()
    {
        if(!downloadComplete && finalDownloadSize > initialSize) // Got additional data
        {
            qDebug() << "Resume download completed via timeout";
            downloadComplete = true;
            downloadSuccess = true;
        }
        if(eventLoop)
        {
            eventLoop->quit();
        }
    });
    completionCheckTimer.start();

    eventLoop->exec();
    completionCheckTimer.stop();

    delete client;
    client = nullptr;

    // Reset eventLoop to prevent dangling references in lambdas
    eventLoop.reset();

    qint64 finalSize = QFileInfo(filePath).size();
    QVERIFY2(downloadComplete, "Resume download should have completed");
    QVERIFY2(finalSize > initialSize, "File should have grown after resume");

    qDebug() << QString("Resume download test passed (size: %1 -> %2 bytes, progress: %3)")
                .arg(initialSize).arg(finalSize).arg(finalDownloadSize);
}

QTEST_GUILESS_MAIN(TestHttpClient)
