#pragma once

/**
 * @file SafeHttpClientGuard.h
 * @brief Thread-safe HTTP connection tracking
 * @details Tracks active connections to prevent crashes on concurrent timeout/response events
 */

#include <QObject>
#include <QMutex>
#include <QSet>
#include <QTimer>
#include <QDateTime>
#include <atomic>
#include <memory>

struct HttpConnectionInfo
{
    qint64 startTime;
    QString uri;
    bool completed = false;
    bool timedOut = false;
    
    HttpConnectionInfo() 
        : startTime(QDateTime::currentMSecsSinceEpoch())
    {}
};
class SafeHttpClientGuard : public QObject
{
    Q_OBJECT
    
public:
    static SafeHttpClientGuard& instance()
    {
        static SafeHttpClientGuard guard;
        return guard;
    }
    qint64 registerConnection(const QString& uri)
    {
        QMutexLocker locker(&m_mutex);
        qint64 connId = m_nextConnectionId++;
        
        HttpConnectionInfo info;
        info.uri = uri;
        m_activeConnections.insert(connId, info);
        
        qDebug() << "[SafeHttpGuard] Registered connection" << connId << "URI:" << uri 
                 << "Total active:" << m_activeConnections.size();
        
        return connId;
    }
    void markCompleted(qint64 connId)
    {
        QMutexLocker locker(&m_mutex);
        if (m_activeConnections.contains(connId))
        {
            m_activeConnections[connId].completed = true;
            qDebug() << "[SafeHttpGuard] Connection" << connId << "completed";
            
            m_activeConnections.remove(connId);
            qDebug() << "[SafeHttpGuard] Unregistered connection" << connId 
                     << "Remaining active:" << m_activeConnections.size();
        }
    }
    void markTimedOut(qint64 connId)
    {
        QMutexLocker locker(&m_mutex);
        if (m_activeConnections.contains(connId))
        {
            m_activeConnections[connId].timedOut = true;
            qWarning() << "[SafeHttpGuard] Connection" << connId << "timed out after"
                       << (QDateTime::currentMSecsSinceEpoch() - m_activeConnections[connId].startTime) / 1000.0
                       << "seconds";
        }
    }
    void unregisterConnection(qint64 connId)
    {
        QMutexLocker locker(&m_mutex);
        if (m_activeConnections.remove(connId))
        {
            qDebug() << "[SafeHttpGuard] Unregistered connection" << connId 
                     << "Remaining active:" << m_activeConnections.size();
        }
    }
    bool isSafeConnection(qint64 connId) const
    {
        QMutexLocker locker(&m_mutex);
        if (!m_activeConnections.contains(connId))
            return false;
        
        const auto& info = m_activeConnections[connId];
        return !info.timedOut && !info.completed;
    }
    
    int activeConnectionCount() const
    {
        QMutexLocker locker(&m_mutex);
        return m_activeConnections.size();
    }
    
    /**
     * @brief Cleanup stale connections (over max timeout)
     * @param maxAgeMs Maximum age in milliseconds
     * @return Number of cleaned up connections
     */
    int cleanupStaleConnections(qint64 maxAgeMs = 120000) // 2 minutes default
    {
        QMutexLocker locker(&m_mutex);
        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        int cleaned = 0;
        
        QList<qint64> staleConnections;
        for (auto it = m_activeConnections.begin(); it != m_activeConnections.end(); ++it)
        {
            qint64 age = currentTime - it.value().startTime;
            if (age > maxAgeMs)
            {
                qWarning() << "[SafeHttpGuard] Cleaning stale connection" << it.key()
                           << "Age:" << age / 1000.0 << "seconds"
                           << "URI:" << it.value().uri;
                staleConnections.append(it.key());
                cleaned++;
            }
        }
        
        // Remove stale connections
        for (qint64 connId : staleConnections)
        {
            m_activeConnections.remove(connId);
        }
        
        if (cleaned > 0)
        {
            qWarning() << "[SafeHttpGuard] Cleaned" << cleaned << "stale connections";
        }
        
        return cleaned;
    }
    
    void forceAbortAll()
    {
        QMutexLocker locker(&m_mutex);
        if (!m_activeConnections.isEmpty())
        {
            qWarning() << "[SafeHttpGuard] Force aborting" << m_activeConnections.size() 
                       << "active connections";
            
            m_activeConnections.clear();
        }
    }
    
    QString getDiagnostics() const
    {
        QMutexLocker locker(&m_mutex);
        QString info;
        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
        
        info += QString("Active connections: %1\n").arg(m_activeConnections.size());
        for (auto it = m_activeConnections.constBegin(); it != m_activeConnections.constEnd(); ++it)
        {
            qint64 age = currentTime - it.value().startTime;
            info += QString("  ID %1: %2s, URI: %3, completed: %4, timedOut: %5\n")
                .arg(it.key())
                .arg(age / 1000.0, 0, 'f', 1)
                .arg(it.value().uri)
                .arg(it.value().completed ? "yes" : "no")
                .arg(it.value().timedOut ? "yes" : "no");
        }
        
        return info;
    }

private:
    explicit SafeHttpClientGuard(QObject* parent = nullptr)
        : QObject(parent)
        , m_nextConnectionId(1)
    {
        m_cleanupTimer = new QTimer(this);
        connect(m_cleanupTimer, &QTimer::timeout, this, &SafeHttpClientGuard::onPeriodicCleanup);
        m_cleanupTimer->start(30000);
        
        qDebug() << "[SafeHttpGuard] Initialized with periodic cleanup every 30 seconds";
    }
    
    ~SafeHttpClientGuard()
    {
        if (m_cleanupTimer)
        {
            m_cleanupTimer->stop();
            delete m_cleanupTimer;
            m_cleanupTimer = nullptr;
        }
        
        forceAbortAll();
        
        qDebug() << "[SafeHttpGuard] Destroyed";
    }
    
    SafeHttpClientGuard(const SafeHttpClientGuard&) = delete;
    SafeHttpClientGuard& operator=(const SafeHttpClientGuard&) = delete;

private slots:
    void onPeriodicCleanup()
    {
        int cleaned = cleanupStaleConnections();
        if (cleaned > 0 || activeConnectionCount() > 0)
        {
            qDebug() << "[SafeHttpGuard] Periodic cleanup: removed" << cleaned 
                     << "stale connections, active:" << activeConnectionCount();
        }
    }

private:
    mutable QMutex m_mutex;
    QMap<qint64, HttpConnectionInfo> m_activeConnections;
    std::atomic<qint64> m_nextConnectionId;
    QTimer* m_cleanupTimer;
};
class HttpConnectionGuard
{
public:
    explicit HttpConnectionGuard(const QString& uri)
        : m_connectionId(SafeHttpClientGuard::instance().registerConnection(uri))
        , m_released(false)
    {
    }
    
    ~HttpConnectionGuard()
    {
        if (!m_released)
        {
            SafeHttpClientGuard::instance().unregisterConnection(m_connectionId);
        }
    }
    
    qint64 connectionId() const { return m_connectionId; }
    
    void markCompleted()
    {
        SafeHttpClientGuard::instance().markCompleted(m_connectionId);
        m_released = true;
    }
    
    void markTimedOut()
    {
        SafeHttpClientGuard::instance().markTimedOut(m_connectionId);
        m_released = true;
    }
    
    bool isSafe() const
    {
        return SafeHttpClientGuard::instance().isSafeConnection(m_connectionId);
    }
    
private:
    qint64 m_connectionId;
    bool m_released;
    
    HttpConnectionGuard(const HttpConnectionGuard&) = delete;
    HttpConnectionGuard& operator=(const HttpConnectionGuard&) = delete;
};

constexpr int SAFE_HTTP_TIMEOUT_MS = 45000;

/**
 * @brief Maximum allowed connection age before forced cleanup
 */
constexpr qint64 MAX_CONNECTION_AGE_MS = 120000; // 2 minutes

/**
 * @brief Warning threshold for long-running connections
 */
constexpr qint64 WARNING_CONNECTION_AGE_MS = 60000; // 1 minute

