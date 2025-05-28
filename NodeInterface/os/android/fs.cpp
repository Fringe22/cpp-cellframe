#ifdef Q_OS_ANDROID

#include "fs.h"

namespace dap_android {
namespace fs {

QDir getApplicationFilesStorageDir()
{
    auto androidContext = QtAndroid::androidContext();
    QAndroidJniObject dir = QAndroidJniObject::fromString(QString(""));
    QAndroidJniObject path = androidContext.callObjectMethod("getExternalFilesDir",
                                                            "(Ljava/lang/String;)Ljava/io/File;",
                                                            dir.object());
    return QDir(path.toString());
}


}
}
#endif
