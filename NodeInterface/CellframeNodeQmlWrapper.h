#ifndef CELLFRAMENODEQMLWRAPPER_H
#define CELLFRAMENODEQMLWRAPPER_H

#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTimer>
#include <QtConcurrent/QtConcurrent>
#include <QThreadPool>

#include "CellframeNode.h"
#include "node_globals/NodeGlobals.h"

class CellframeNodeQmlWrapper : public QObject
{
    Q_OBJECT
public:
    explicit CellframeNodeQmlWrapper(QQmlApplicationEngine *engine, QObject *parent = nullptr);

    Q_PROPERTY (bool    nodeInstalled       READ nodeInstalled       NOTIFY nodeInstalledChange)
    Q_PROPERTY (bool    nodeServiceLoaded   READ nodeServiceLoaded   NOTIFY nodeServiceLoadedChange)
    Q_PROPERTY (bool    nodeRunning         READ nodeRunning         NOTIFY nodeRunningChange)
    Q_PROPERTY (QString nodeVersion         READ nodeVersion         NOTIFY nodeVersionChange)

    Q_INVOKABLE bool    nodeInstalled();
    Q_INVOKABLE bool    nodeServiceLoaded();
    Q_INVOKABLE bool    nodeRunning();
    Q_INVOKABLE QString nodeVersion();

    Q_INVOKABLE void enableNodeService();
    Q_INVOKABLE void disableNodeService();
    Q_INVOKABLE void startNode();
    Q_INVOKABLE void stopNode();

private:
    QQmlApplicationEngine* m_engine;

#ifndef Q_OS_ANDROID
    QTimer *m_updateNodeServiceStatusTimer;
#endif

    bool s_nodeInstalled{false};
    bool s_nodeServiceLoaded{false};
    bool s_nodeRunning{false};
    QString s_nodeVersion{""};

private:
    void configCommand(std::string cmd);

signals:
    void nodeInstalledChange();
    void nodeServiceLoadedChange();
    void nodeRunningChange();
    void nodeVersionChange();

    void signalServiceLoadedChange();
};

#endif // CELLFRAMENODEQMLWRAPPER_H
