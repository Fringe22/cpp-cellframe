#ifdef Q_OS_ANDROID

#ifndef ANDROID_HELPERS_NODE_H
#define ANDROID_HELPERS_NODE_H

#include <QFile>
#include <QDir>
#include <QtAndroid>

namespace dap_android {
namespace node {

    bool nodeServicePresent();
    bool nodeServiceReady();
    bool nodeServiceRunning();

    QString nodeServiceVersion();
    bool nodeConfigExec(QString req);

}
}

#endif  