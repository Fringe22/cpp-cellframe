#include "test_HttpClient.h"

TestHttpClient::TestHttpClient(QObject *parent)
    : QObject(parent), m_testGetSuccess(false), m_testPostSuccess(false), m_testHeadersSuccess(false), m_testProgressSuccess(false), m_testStreamSuccess(false), m_testThreadSuccess(false), m_testErrorSuccess(false), m_completedRequests(0), m_lastProgress(0), m_totalSize(0)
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
    // qDebug() << "\n=== Testing GET request for latest version (HTTP) ===";
    // qDebug() << "Target: pub.cellframe.net:80 Path: /linux/cellframe-wallet/master/latest-amd64";

    // // Test 1: GET request to check the latest version via HTTP (port 80)
    // HttpClient *versionClient = new HttpClient("pub.cellframe.net", 80);
    // versionClient->setConnectTimeout(3000); // 3 seconds timeout

    // // Create headers for GET request
    // QMap<QString, QString> headers;
    // headers["Accept"] = "text/plain";
    // headers["User-Agent"] = "CellframeWallet-RegTest/1.0";

    // // Reset test state
    // m_testGetSuccess = false;
    // m_completedRequests = 0;

    // // Use headers for HTTP GET request
    // versionClient->Get("/linux/cellframe-wallet/master/latest-amd64",
    //                   headers,
    //                   [this](const void* data, size_t dataSize, int statusCode) {
    //                       // this->handleVersionResponse(data, dataSize, statusCode);
    //                   },
    //                   [this](int errorCode, const QString& errorMsg) {
    //                       this->handleGetError(errorCode, errorMsg);
    //                   });

    // // Set a timeout for the test
    // QTimer::singleShot(3000, &m_eventLoop, [this]() {
    //     m_eventLoop.quit();
    //     QFAIL("Test timeout reached");
    // });

    // // Wait for response
    // m_eventLoop.exec();

    // // Cleanup
    // delete versionClient;

    // // Verify test results
    // QVERIFY2(m_testGetSuccess, "GET request failed");
}

void TestHttpClient::testPostRequest()
{
    qDebug() << "\n=== Testing POST request with JSON-RPC ===";
    qDebug() << "Target: dev.rpc.cellframe.net:80 Path: /";

    // Test 2: POST request with JSON-RPC to Cellframe node
    HttpClient *rpcClient = new HttpClient("dev.rpc.cellframe.net", 80);
    rpcClient->setConnectTimeout(3000); // 3 seconds timeout

    // Reset test state
    m_testPostSuccess = false;
    m_completedRequests = 0;

    QJsonObject jsonData;
    jsonData["method"] = "version";
    jsonData["params"] = QJsonArray();
    jsonData["id"] = 1;

    QByteArray postData = QJsonDocument(jsonData).toJson();
    rpcClient->Post("/", postData, "application/json", [this](const void *data, size_t dataSize, int statusCode)
                    { this->handleRpcResponse(data, dataSize, statusCode); }, [this](int errorCode, const QString &errorMsg)
                    { this->handlePostError(errorCode, errorMsg); });

    // Set a timeout for the test
    QTimer::singleShot(3000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Test timeout reached"); });

    // Wait for response
    m_eventLoop.exec();

    // Cleanup
    delete rpcClient;

    // Verify test results
    QVERIFY2(m_testPostSuccess, "POST request failed");
}

void TestHttpClient::testGetWithHeaders()
{
    qDebug() << "\n=== Testing GET request with header access ===";
    qDebug() << "Target: httpbin.org:80 Path: /get";

    HttpClient *headerClient = new HttpClient("httpbin.org", 80);
    headerClient->setConnectTimeout(5000);

    // Reset test state
    m_testHeadersSuccess = false;
    m_lastHeaders.clear();

    QMap<QString, QString> requestHeaders;
    requestHeaders["User-Agent"] = "HttpClient-Test/1.0";
    requestHeaders["X-Test-Header"] = "test-value";

    headerClient->GetWithHeaders("/get", requestHeaders, [this](const void *data, size_t dataSize, const QMap<QString, QString> &headers, int statusCode)
                                 { this->handleHeadersResponse(data, dataSize, headers, statusCode); }, [this](int errorCode, const QString &errorMsg)
                                 { this->handleEnhancedError(errorCode, errorMsg); });

    // Set timeout
    QTimer::singleShot(5000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Headers test timeout reached"); });

    m_eventLoop.exec();

    delete headerClient;
    QVERIFY2(m_testHeadersSuccess, "GET with headers test failed");
}

void TestHttpClient::testRedirectHandling()
{
    qDebug() << "\n=== Testing redirect handling ===";
    qDebug() << "Target: httpbin.org:80 Path: /redirect/2";

    HttpClient *redirectClient = new HttpClient("httpbin.org", 80);
    redirectClient->setConnectTimeout(5000);
    redirectClient->setAutoRedirect(true, 5);

    // Monitor redirect signals
    QSignalSpy redirectSpy(redirectClient, &HttpClient::redirected);

    bool redirectTestSuccess = false;

    redirectClient->Get("/redirect/2", [&redirectTestSuccess, this](const void *data, size_t dataSize, int statusCode)
                        {
                           qDebug() << "Redirect test - Final status:" << statusCode;
                           if (statusCode == 200) {
                               redirectTestSuccess = true;
                           }
                           m_eventLoop.quit(); }, [this](int errorCode, const QString &errorMsg)
                        {
                           qDebug() << "Redirect test error:" << errorMsg;
                           m_eventLoop.quit(); });

    QTimer::singleShot(10000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Redirect test timeout reached"); });

    m_eventLoop.exec();

    delete redirectClient;

    qDebug() << "Redirect signals emitted:" << redirectSpy.count();
    QVERIFY2(redirectTestSuccess, "Redirect handling test failed");
}

void TestHttpClient::testProgressTracking()
{
    qDebug() << "\n=== Testing progress tracking ===";
    qDebug() << "Target: httpbin.org:80 Path: /bytes/10240";

    HttpClient *progressClient = new HttpClient("httpbin.org", 80);
    progressClient->setConnectTimeout(5000);

    // Monitor progress signals
    QSignalSpy progressSpy(progressClient, &HttpClient::downloadProgress);

    // Reset test state
    m_testProgressSuccess = false;
    m_lastProgress = 0;
    m_totalSize = 0;

    progressClient->GetFile("/bytes/10240", QMap<QString, QString>(), [this](const void *data, size_t dataSize, int statusCode)
                            {
                               qDebug() << "Progress test - Response size:" << dataSize << "Status:" << statusCode;
                               if (statusCode == 200 && dataSize == 10240) {
                                   m_testProgressSuccess = true;
                               }
                               m_eventLoop.quit(); }, [this](size_t downloaded, size_t total)
                            { this->handleProgressUpdate(downloaded, total); }, [this](int errorCode, const QString &errorMsg)
                            { this->handleEnhancedError(errorCode, errorMsg); });

    QTimer::singleShot(10000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Progress test timeout reached"); });

    m_eventLoop.exec();

    delete progressClient;

    qDebug() << "Progress signals emitted:" << progressSpy.count();
    qDebug() << "Final progress:" << m_lastProgress << "/" << m_totalSize;
    QVERIFY2(m_testProgressSuccess, "Progress tracking test failed");
}

void TestHttpClient::testStreamProcessing()
{
    qDebug() << "\n=== Testing stream processing ===";
    qDebug() << "Target: httpbin.org:80 Path: /bytes/8192";

    HttpClient *streamClient = new HttpClient("httpbin.org", 80);
    streamClient->setConnectTimeout(5000);

    // Reset test state
    m_testStreamSuccess = false;
    m_streamBuffer.clear();

    streamClient->GetStream("/bytes/8192", QMap<QString, QString>(), [this](const void *chunk, size_t chunkSize, bool isLast)
                            { this->handleStreamChunk(chunk, chunkSize, isLast); }, [this](size_t downloaded, size_t total)
                            { qDebug() << "Stream progress:" << downloaded << "/" << total; }, [this](int errorCode, const QString &errorMsg)
                            { this->handleEnhancedError(errorCode, errorMsg); });

    QTimer::singleShot(10000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Stream test timeout reached"); });

    m_eventLoop.exec();

    delete streamClient;

    qDebug() << "Stream buffer size:" << m_streamBuffer.size();
    QVERIFY2(m_testStreamSuccess, "Stream processing test failed");
}

void TestHttpClient::testThreadSafety()
{
    qDebug() << "\n=== Testing thread safety ===";

    // Simple thread safety test - multiple sequential requests
    bool allRequestsSucceeded = true;
    int completedRequests = 0;
    const int totalRequests = 3;

    for (int i = 0; i < totalRequests; ++i)
    {
        HttpClient *threadClient = new HttpClient("httpbin.org", 80);
        threadClient->setConnectTimeout(5000);

        threadClient->Get(QString("/delay/%1").arg(i + 1), [&completedRequests, &allRequestsSucceeded, totalRequests, this](const void *data, size_t dataSize, int statusCode)
                          {
                             Q_UNUSED(data)
                             Q_UNUSED(dataSize)
                             completedRequests++;
                             if (statusCode != 200) {
                                 allRequestsSucceeded = false;
                             }
                             qDebug() << "Thread test request" << completedRequests << "completed with status" << statusCode;
                             if (completedRequests >= totalRequests) {
                                 m_eventLoop.quit();
                             } }, [&allRequestsSucceeded, this](int errorCode, const QString &errorMsg)
                          {
                             Q_UNUSED(errorCode)
                             Q_UNUSED(errorMsg)
                             allRequestsSucceeded = false;
                             m_eventLoop.quit(); });

        delete threadClient; // Clean up immediately for this simple test
    }

    QTimer::singleShot(20000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Thread safety test timeout reached"); });

    m_eventLoop.exec();

    m_testThreadSuccess = allRequestsSucceeded && (completedRequests == totalRequests);
    qDebug() << "Thread safety test - Completed:" << completedRequests << "/" << totalRequests;
    QVERIFY2(m_testThreadSuccess, "Thread safety test failed");
}

void TestHttpClient::testErrorHandling()
{
    qDebug() << "\n=== Testing error handling ===";
    qDebug() << "Target: non-existent-server-12345.com:80";

    HttpClient *errorClient = new HttpClient("non-existent-server-12345.com", 80);
    errorClient->setConnectTimeout(2000); // Short timeout for quick failure

    // Reset test state
    m_testErrorSuccess = false;

    errorClient->Get("/test", [this](const void *data, size_t dataSize, int statusCode)
                     {
                        Q_UNUSED(data)
                        Q_UNUSED(dataSize)
                        Q_UNUSED(statusCode)
                        // Should not reach here
                        m_eventLoop.quit(); }, [this](int errorCode, const QString &errorMsg)
                     {
                        qDebug() << "Expected error received:" << errorCode << "-" << errorMsg;
                        m_testErrorSuccess = true; // Error was properly handled
                        m_eventLoop.quit(); });

    QTimer::singleShot(5000, &m_eventLoop, [this]()
                       {
        m_eventLoop.quit();
        QFAIL("Error handling test timeout reached"); });

    m_eventLoop.exec();

    delete errorClient;
    QVERIFY2(m_testErrorSuccess, "Error handling test failed");
}

// Original handlers
void TestHttpClient::handleVersionResponse(const void *data, size_t dataSize, int statusCode)
{
    qDebug() << "HTTP GET Response received:";
    qDebug() << "Status code:" << statusCode;

    QCOMPARE(statusCode, 200);

    if (data && dataSize > 0)
    {
        QByteArray responseData(static_cast<const char *>(data), dataSize);
        qDebug() << "Response data:" << responseData;

        // If the response contains any data, consider the test successful
        if (!responseData.isEmpty())
        {
            m_testGetSuccess = true;
            qDebug() << "Version check GET test PASSED";
        }
    }
    else
    {
        QFAIL("Empty response data for version check");
    }

    m_eventLoop.quit();
}

void TestHttpClient::handleRpcResponse(const void *data, size_t dataSize, int statusCode)
{
    qDebug() << "HTTP POST Response received:";
    qDebug() << "Status code:" << statusCode;

    QCOMPARE(statusCode, 200);

    if (data && dataSize > 0)
    {
        QByteArray responseData(static_cast<const char *>(data), dataSize);
        qDebug() << "Response data:" << responseData;

        // Attempt to parse JSON
        QJsonParseError parseError;
        QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData, &parseError);
        QCOMPARE(parseError.error, QJsonParseError::NoError);

        if (!jsonDoc.isNull() && !jsonDoc.isEmpty())
        {
            m_testPostSuccess = true;
            qDebug() << "RPC POST test PASSED";
        }
        else
        {
            QFAIL("Empty or invalid JSON response");
        }
    }
    else
    {
        QFAIL("Empty response data for RPC test");
    }

    m_eventLoop.quit();
}

void TestHttpClient::handleGetError(int errorCode, const QString &errorMsg)
{
    QString failMessage = QString("HTTP GET Error: code=%1, message=%2").arg(errorCode).arg(errorMsg);
    QFAIL(qPrintable(failMessage));
    m_eventLoop.quit();
}

void TestHttpClient::handlePostError(int errorCode, const QString &errorMsg)
{
    QString failMessage = QString("HTTP POST Error: code=%1, message=%2").arg(errorCode).arg(errorMsg);
    QFAIL(qPrintable(failMessage));
    m_eventLoop.quit();
}

// New enhanced handlers
void TestHttpClient::handleHeadersResponse(const void *data, size_t dataSize, const QMap<QString, QString> &headers, int statusCode)
{
    qDebug() << "Headers response received - Status:" << statusCode;
    qDebug() << "Headers count:" << headers.size();

    m_lastHeaders = headers;

    // Check for typical HTTP headers
    if (statusCode == 200 && !headers.isEmpty())
    {
        // Look for Content-Type header (case insensitive)
        bool hasContentType = false;
        for (auto it = headers.begin(); it != headers.end(); ++it)
        {
            if (it.key().toLower() == "content-type")
            {
                hasContentType = true;
                break;
            }
        }

        if (hasContentType)
        {
            m_testHeadersSuccess = true;
            qDebug() << "Headers test PASSED";
        }
    }

    m_eventLoop.quit();
}

void TestHttpClient::handleProgressUpdate(size_t downloaded, size_t total)
{
    m_lastProgress = downloaded;
    m_totalSize = total;
    qDebug() << "Progress update:" << downloaded << "/" << total;
}

void TestHttpClient::handleStreamChunk(const void *chunk, size_t chunkSize, bool isLast)
{
    m_streamBuffer.append(static_cast<const char *>(chunk), chunkSize);
    qDebug() << "Stream chunk received:" << chunkSize << "bytes, isLast:" << isLast << "Total:" << m_streamBuffer.size();

    if (isLast)
    {
        if (m_streamBuffer.size() == 8192)
        {
            m_testStreamSuccess = true;
            qDebug() << "Stream test PASSED";
        }
        m_eventLoop.quit();
    }
}

void TestHttpClient::handleEnhancedError(int errorCode, const QString &errorMsg)
{
    qDebug() << "Enhanced error handler - Code:" << errorCode << "Message:" << errorMsg;
    m_eventLoop.quit();
}

QTEST_GUILESS_MAIN(TestHttpClient)
