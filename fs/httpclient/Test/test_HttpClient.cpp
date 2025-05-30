#include "test_HttpClient.h"

TestHttpClient::TestHttpClient(QObject *parent)
    : QObject(parent)
    , m_testGetSuccess(false)
    , m_testPostSuccess(false)
    , m_completedRequests(0)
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
    rpcClient->Post("/",
                   postData,
                   "application/json",
                   [this](const void* data, size_t dataSize, int statusCode) {
                       this->handleRpcResponse(data, dataSize, statusCode);
                   },
                   [this](int errorCode, const QString& errorMsg) {
                       this->handlePostError(errorCode, errorMsg);
                   });

    // Set a timeout for the test
    QTimer::singleShot(3000, &m_eventLoop, [this]() {
        m_eventLoop.quit();
        QFAIL("Test timeout reached");
    });

    // Wait for response
    m_eventLoop.exec();

    // Cleanup
    delete rpcClient;

    // Verify test results
    QVERIFY2(m_testPostSuccess, "POST request failed");
}

void TestHttpClient::handleVersionResponse(const void* data, size_t dataSize, int statusCode)
{
    qDebug() << "HTTP GET Response received:";
    qDebug() << "Status code:" << statusCode;

    QCOMPARE(statusCode, 200);

    if (data && dataSize > 0)
    {
        QByteArray responseData(static_cast<const char*>(data), dataSize);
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

void TestHttpClient::handleRpcResponse(const void* data, size_t dataSize, int statusCode)
{
    qDebug() << "HTTP POST Response received:";
    qDebug() << "Status code:" << statusCode;

    QCOMPARE(statusCode, 200);

    if (data && dataSize > 0)
    {
        QByteArray responseData(static_cast<const char*>(data), dataSize);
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

void TestHttpClient::handleGetError(int errorCode, const QString& errorMsg)
{
    QString failMessage = QString("HTTP GET Error: code=%1, message=%2").arg(errorCode).arg(errorMsg);
    QFAIL(qPrintable(failMessage));
    m_eventLoop.quit();
}

void TestHttpClient::handlePostError(int errorCode, const QString& errorMsg)
{
    QString failMessage = QString("HTTP POST Error: code=%1, message=%2").arg(errorCode).arg(errorMsg);
    QFAIL(qPrintable(failMessage));
    m_eventLoop.quit();
}

QTEST_GUILESS_MAIN(TestHttpClient) 
