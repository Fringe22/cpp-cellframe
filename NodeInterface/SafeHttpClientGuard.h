#pragma once

/**
 * @file SafeHttpClientGuard.h
 * @brief Thread-safe HTTP connection tracking
 * @details Tracks active connections to prevent crashes on concurrent timeout/response events
 */

#include <QObject>
#include <QMutex>
#include <QMap>
#include <QTimer>
#include <QString>
#include <atomic>
#include <memory>

/**
 * @brief Connection information structure
 */
struct HttpConnectionInfo
{
    qint64 startTime;
    QString uri;
    bool completed;
    bool timedOut;
    
    HttpConnectionInfo();
};

/**
 * @brief Thread-safe HTTP connection tracker (Singleton)
 * @details Manages lifecycle of HTTP connections to prevent race conditions
 */
class SafeHttpClientGuard : public QObject
{
    Q_OBJECT
    
public:
    /**
     * @brief Get singleton instance
     * @return Reference to singleton instance
     */
    static SafeHttpClientGuard& instance();
    
    /**
     * @brief Explicitly destroy singleton (call before QApplication destruction)
     */
    static void destroyInstance();
    
    /**
     * @brief Register new HTTP connection
     * @param uri Connection URI
     * @return Unique connection ID
     */
    qint64 registerConnection(const QString& uri);
    
    /**
     * @brief Mark connection as completed
     * @param connId Connection ID
     */
    void markCompleted(qint64 connId);
    
    /**
     * @brief Mark connection as timed out
     * @param connId Connection ID
     */
    void markTimedOut(qint64 connId);
    
    /**
     * @brief Unregister connection
     * @param connId Connection ID
     */
    void unregisterConnection(qint64 connId);
    
    /**
     * @brief Check if connection is safe to use
     * @param connId Connection ID
     * @return true if connection is safe (not timed out or completed)
     */
    bool isSafeConnection(qint64 connId) const;
    
    /**
     * @brief Get active connection count
     * @return Number of active connections
     */
    int activeConnectionCount() const;
    
    /**
     * @brief Cleanup stale connections (over max timeout)
     * @param maxAgeMs Maximum age in milliseconds
     * @return Number of cleaned up connections
     */
    int cleanupStaleConnections(qint64 maxAgeMs = 120000);
    
    /**
     * @brief Force abort all active connections
     */
    void forceAbortAll();
    
    /**
     * @brief Get diagnostics string
     * @return Diagnostic information about active connections
     */
    QString getDiagnostics() const;

private:
    explicit SafeHttpClientGuard(QObject* parent = nullptr);
    ~SafeHttpClientGuard() override;
    
    SafeHttpClientGuard(const SafeHttpClientGuard&) = delete;
    SafeHttpClientGuard& operator=(const SafeHttpClientGuard&) = delete;

private slots:
    void onPeriodicCleanup();

private:
    static SafeHttpClientGuard* s_instance;
    static QMutex s_instanceMutex;
    
    mutable QMutex m_mutex;
    QMap<qint64, HttpConnectionInfo> m_activeConnections;
    std::atomic<qint64> m_nextConnectionId;
    QTimer* m_cleanupTimer;
};

/**
 * @brief RAII guard for HTTP connection lifecycle
 */
class HttpConnectionGuard
{
public:
    explicit HttpConnectionGuard(const QString& uri);
    ~HttpConnectionGuard();
    
    qint64 connectionId() const;
    void markCompleted();
    void markTimedOut();
    bool isSafe() const;
    
private:
    qint64 m_connectionId;
    bool m_released;
    
    HttpConnectionGuard(const HttpConnectionGuard&) = delete;
    HttpConnectionGuard& operator=(const HttpConnectionGuard&) = delete;
};

// Timeout constants
constexpr int SAFE_HTTP_TIMEOUT_MS = 45000;
constexpr qint64 MAX_CONNECTION_AGE_MS = 120000;
constexpr qint64 WARNING_CONNECTION_AGE_MS = 60000;
