#pragma once

#include <QObject>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QEventLoop>
#include <QSignalSpy>
#include <QtTest>
#include "../HttpClient.h"

// Add headers for dap-sdk initialization
extern "C"
{
#include "dap_common.h"
#include "dap_events.h"
#include "dap_client.h"
}

class TestHttpClient : public QObject
{
    Q_OBJECT

public:
    explicit TestHttpClient(QObject *parent = nullptr);
    virtual ~TestHttpClient();

private slots:
    void initTestCase();
    void cleanupTestCase();

    void testGetRequest();
    void testPostRequest();

    // New test methods for enhanced features
    void testGetWithHeaders();
    void testRedirectHandling();
    void testProgressTracking();
    void testStreamProcessing();
    void testThreadSafety();
    void testErrorHandling();

private:
    // Original handlers
    void handleVersionResponse(const void *data, size_t dataSize, int statusCode);
    void handleRpcResponse(const void *data, size_t dataSize, int statusCode);
    void handleGetError(int errorCode, const QString &errorMsg);
    void handlePostError(int errorCode, const QString &errorMsg);

    // New handlers for enhanced features
    void handleHeadersResponse(const void *data, size_t dataSize, const QMap<QString, QString> &headers, int statusCode);
    void handleProgressUpdate(size_t downloaded, size_t total);
    void handleStreamChunk(const void *chunk, size_t chunkSize, bool isLast);
    void handleEnhancedError(int errorCode, const QString &errorMsg);

    // Test state variables
    bool m_testGetSuccess;
    bool m_testPostSuccess;
    bool m_testHeadersSuccess;
    bool m_testProgressSuccess;
    bool m_testStreamSuccess;
    bool m_testThreadSuccess;
    bool m_testErrorSuccess;

    int m_completedRequests;
    static const int EXPECTED_REQUESTS = 2;
    QEventLoop m_eventLoop;

    // Enhanced test tracking
    QMap<QString, QString> m_lastHeaders;
    QByteArray m_streamBuffer;
    size_t m_lastProgress;
    size_t m_totalSize;
};