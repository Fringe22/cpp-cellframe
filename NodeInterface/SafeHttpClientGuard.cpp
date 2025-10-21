/**
 * @file SafeHttpClientGuard.cpp
 * @brief Implementation of thread-safe HTTP connection tracking
 */

#include "SafeHttpClientGuard.h"
#include <QDateTime>
#include <QDebug>

// ============================================================================
// HttpConnectionInfo
// ============================================================================

HttpConnectionInfo::HttpConnectionInfo()
    : startTime(QDateTime::currentMSecsSinceEpoch())
    , completed(false)
    , timedOut(false)
{
}

// ============================================================================
// SafeHttpClientGuard - Singleton management
// ============================================================================

SafeHttpClientGuard* SafeHttpClientGuard::s_instance = nullptr;
QMutex SafeHttpClientGuard::s_instanceMutex;

SafeHttpClientGuard& SafeHttpClientGuard::instance()
{
    if (!s_instance)
    {
        QMutexLocker locker(&s_instanceMutex);
        if (!s_instance)
        {
            s_instance = new SafeHttpClientGuard();
            qDebug() << "[SafeHttpGuard] Singleton instance created";
        }
    }
    return *s_instance;
}

void SafeHttpClientGuard::destroyInstance()
{
    QMutexLocker locker(&s_instanceMutex);
    if (s_instance)
    {
        qDebug() << "[SafeHttpGuard] Explicitly destroying singleton instance";
        delete s_instance;
        s_instance = nullptr;
    }
}

// ============================================================================
// SafeHttpClientGuard - Constructor/Destructor
// ============================================================================

SafeHttpClientGuard::SafeHttpClientGuard(QObject* parent)
    : QObject(parent)
    , m_nextConnectionId(1)
    , m_cleanupTimer(nullptr)
{
    m_cleanupTimer = new QTimer(this);
    connect(m_cleanupTimer, &QTimer::timeout, this, &SafeHttpClientGuard::onPeriodicCleanup);
    m_cleanupTimer->start(30000);
    
    qDebug() << "[SafeHttpGuard] Initialized with periodic cleanup every 30 seconds";
}

SafeHttpClientGuard::~SafeHttpClientGuard()
{
    qDebug() << "[SafeHttpGuard] Destructor called";
    
    if (m_cleanupTimer)
    {
        m_cleanupTimer->stop();
        m_cleanupTimer->deleteLater();
        m_cleanupTimer = nullptr;
    }
    
    forceAbortAll();
    
    qDebug() << "[SafeHttpGuard] Destroyed";
}

// ============================================================================
// SafeHttpClientGuard - Connection management
// ============================================================================

qint64 SafeHttpClientGuard::registerConnection(const QString& uri)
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

void SafeHttpClientGuard::markCompleted(qint64 connId)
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

void SafeHttpClientGuard::markTimedOut(qint64 connId)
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

void SafeHttpClientGuard::unregisterConnection(qint64 connId)
{
    QMutexLocker locker(&m_mutex);
    if (m_activeConnections.remove(connId))
    {
        qDebug() << "[SafeHttpGuard] Unregistered connection" << connId 
                 << "Remaining active:" << m_activeConnections.size();
    }
}

bool SafeHttpClientGuard::isSafeConnection(qint64 connId) const
{
    QMutexLocker locker(&m_mutex);
    if (!m_activeConnections.contains(connId))
        return false;
    
    const auto& info = m_activeConnections[connId];
    return !info.timedOut && !info.completed;
}

int SafeHttpClientGuard::activeConnectionCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_activeConnections.size();
}

int SafeHttpClientGuard::cleanupStaleConnections(qint64 maxAgeMs)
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

void SafeHttpClientGuard::forceAbortAll()
{
    QMutexLocker locker(&m_mutex);
    if (!m_activeConnections.isEmpty())
    {
        qWarning() << "[SafeHttpGuard] Force aborting" << m_activeConnections.size() 
                   << "active connections";
        
        m_activeConnections.clear();
    }
}

QString SafeHttpClientGuard::getDiagnostics() const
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

// ============================================================================
// SafeHttpClientGuard - Slots
// ============================================================================

void SafeHttpClientGuard::onPeriodicCleanup()
{
    int cleaned = cleanupStaleConnections();
    if (cleaned > 0 || activeConnectionCount() > 0)
    {
        qDebug() << "[SafeHttpGuard] Periodic cleanup: removed" << cleaned 
                 << "stale connections, active:" << activeConnectionCount();
    }
}

// ============================================================================
// HttpConnectionGuard
// ============================================================================

HttpConnectionGuard::HttpConnectionGuard(const QString& uri)
    : m_connectionId(SafeHttpClientGuard::instance().registerConnection(uri))
    , m_released(false)
{
}

HttpConnectionGuard::~HttpConnectionGuard()
{
    if (!m_released)
    {
        SafeHttpClientGuard::instance().unregisterConnection(m_connectionId);
    }
}

qint64 HttpConnectionGuard::connectionId() const
{
    return m_connectionId;
}

void HttpConnectionGuard::markCompleted()
{
    SafeHttpClientGuard::instance().markCompleted(m_connectionId);
    m_released = true;
}

void HttpConnectionGuard::markTimedOut()
{
    SafeHttpClientGuard::instance().markTimedOut(m_connectionId);
    m_released = true;
}

bool HttpConnectionGuard::isSafe() const
{
    return SafeHttpClientGuard::instance().isSafeConnection(m_connectionId);
}

