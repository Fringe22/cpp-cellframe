#ifndef ANDROID_HELPERS_FS_H
#define ANDROID_HELPERS_FS_H

#ifdef Q_OS_ANDROID

#include <QFile>
#include <QDir>
#include <QtAndroid>

namespace dap_android {
namespace fs {

    QDir getApplicationFilesStorageDir();
}
}

#endif
#endif