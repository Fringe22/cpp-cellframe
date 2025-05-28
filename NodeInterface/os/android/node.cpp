#ifdef Q_OS_ANDROID

#include "node.h"
#include <QtAndroid>
#include <QDebug>

namespace dap_android {
namespace node {

    bool nodeServicePresent() {
        auto androidActivity = QtAndroid::androidActivity();       
        auto res = androidActivity.callMethod<jboolean>("isNodeServicePresent");
        return res;
    }

    
    bool nodeServiceReady()
    {
        auto androidActivity = QtAndroid::androidActivity();       
        auto res = androidActivity.callMethod<jboolean>("isNodeServiceReady");
        return res;
    }

    bool nodeServiceRunning()
    {
        auto androidActivity = QtAndroid::androidActivity();       
        auto res = androidActivity.callMethod<jboolean>("isNodeServiceRunning");
        return res;
    }
    

    QString nodeServiceVersion() { 
        return "";
    }

    bool nodeConfigExec(QString req){
     //   auto androidActivity = QtAndroid::androidActivity();       
     //   auto res = androidActivity.callMethod<jstring>("nodeConfig","(S)", req);
     //   return res;
    }

}
}

#endif