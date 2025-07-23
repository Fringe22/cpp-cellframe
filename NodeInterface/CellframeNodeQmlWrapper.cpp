#include "CellframeNodeQmlWrapper.h"

QString stdStringConvert(const std::string& str)
{
    return QString::fromUtf8(str.data(), int(str.size()));
}

CellframeNodeQmlWrapper::CellframeNodeQmlWrapper(QQmlApplicationEngine *engine, QObject *parent)
    : QObject{parent},
    m_engine(engine)
{
    m_engine->rootContext()->setContextProperty("cellframeNodeWrapper", this);

#if !defined(Q_OS_ANDROID) && !defined(Q_OS_IOS)
    m_updateNodeServiceStatusTimer = new QTimer(this);
    connect(m_updateNodeServiceStatusTimer, &QTimer::timeout, this, [this] (){
        nodeInstalled();
        nodeServiceLoaded();
        nodeRunning();
        emit signalServiceLoadedChange();
    });
    m_updateNodeServiceStatusTimer->start(5000);
#endif
}

bool CellframeNodeQmlWrapper::nodeInstalled()
{
    bool buff = cellframe_node::getCellframeNodeInterface(DapNodeMode::getNodeMode()==DapNodeMode::LOCAL ? "local": DapNodeMode::getRPCAddress())->nodeInstalled();
    if(buff == s_nodeInstalled)
        return s_nodeInstalled;

    s_nodeInstalled = buff;
    emit nodeInstalledChange();

    return s_nodeInstalled;
}

bool CellframeNodeQmlWrapper::nodeServiceLoaded()
{
    bool buff = cellframe_node::getCellframeNodeInterface(DapNodeMode::getNodeMode()==DapNodeMode::LOCAL ? "local": DapNodeMode::getRPCAddress())->nodeServiceLoaded();
    if(buff == s_nodeServiceLoaded)
        return s_nodeServiceLoaded;

    s_nodeServiceLoaded = buff;
    emit nodeServiceLoadedChange();
    return s_nodeServiceLoaded;
}

bool CellframeNodeQmlWrapper::nodeRunning()
{
    bool buff = cellframe_node::getCellframeNodeInterface(DapNodeMode::getNodeMode()==DapNodeMode::LOCAL ? "local": DapNodeMode::getRPCAddress())->nodeRunning();
    if(buff == s_nodeRunning)
        return s_nodeRunning;

    s_nodeRunning = buff;
    emit nodeRunningChange();
    return s_nodeRunning;
}

QString CellframeNodeQmlWrapper::nodeVersion()
{
    QString buff = stdStringConvert(cellframe_node::getCellframeNodeInterface(DapNodeMode::getNodeMode()==DapNodeMode::LOCAL ? "local": DapNodeMode::getRPCAddress())->nodeVersion().version);
    if(buff == s_nodeVersion)
        return s_nodeVersion;

    s_nodeVersion = buff;
    emit nodeVersionChange();
    return s_nodeVersion;
}

void CellframeNodeQmlWrapper::enableNodeService()
{
    configCommand("-e service enable");
}

void CellframeNodeQmlWrapper::disableNodeService()
{
    configCommand("-e service disable");
}

void CellframeNodeQmlWrapper::startNode()
{
    configCommand("-e service start");
}

void CellframeNodeQmlWrapper::stopNode()
{
    configCommand("-e service stop");
}

void CellframeNodeQmlWrapper::configCommand(std::string cmd)
{
    // Create a copy to avoid potential shared data issues
    std::string cmdCopy = cmd;
    
    (void) QtConcurrent::run([this, cmdCopy]{
        cellframe_node::getCellframeNodeInterface(DapNodeMode::getNodeMode()==DapNodeMode::LOCAL ? "local": DapNodeMode::getRPCAddress())->configCommand(cmdCopy);
    });
}
