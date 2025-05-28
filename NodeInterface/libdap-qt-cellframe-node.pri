HEADERS += \
        $$PWD/CellframeNode.h  \
        $$PWD/httplib.h \
        $$PWD/node_globals/NodeGlobals.h \
        $$PWD/notify/NotificationChannelLocalSocketImpl.h  \
        $$PWD/notify/NotificationChannelTcpSocketImpl.h \
        $$PWD/CellframeNodeQmlWrapper.h

SOURCES += \
        $$PWD/CellframeNode.cpp          \
        $$PWD/CellframeNodeQmlWrapper.cpp \
        $$PWD/httplib.cc \
        $$PWD/node_globals/NodeGlobals.cpp \
        $$PWD/notify/NotificationChannelLocalSocketImpl.cpp  \
        $$PWD/notify/NotificationChannelTcpSocketImpl.cpp

unix:!android:!macos {
    HEADERS += $$PWD/os/linux/CellframeNodeLinuxImpl.h \
               $$PWD/fs_based/CellframeNodeFsBasedImpl.h

    SOURCES += $$PWD/os/linux/CellframeNodeLinuxImpl.cpp \
               $$PWD/fs_based/CellframeNodeFsBasedImpl.cpp

    
}

android {
    HEADERS += $$PWD/os/linux/CellframeNodeLinuxImpl.h \
               $$PWD/fs_based/CellframeNodeFsBasedImpl.h

    SOURCES += $$PWD/os/linux/CellframeNodeLinuxImpl.cpp \
               $$PWD/fs_based/CellframeNodeFsBasedImpl.cpp
}

win32: {
    HEADERS += $$PWD/os/windows/CellframeNodeWindowsImpl.h \
                $$PWD/fs_based/CellframeNodeFsBasedImpl.h
                
    SOURCES += $$PWD/os/windows/CellframeNodeWindowsImpl.cpp \ 
                $$PWD/fs_based/CellframeNodeFsBasedImpl.cpp


}

macos: {
    HEADERS += $$PWD/os/macos/CellframeNodeMacosImpl.h \
                $$PWD/fs_based/CellframeNodeFsBasedImpl.h
                
    SOURCES += $$PWD/os/macos/CellframeNodeMacosImpl.cpp \ 
                $$PWD/fs_based/CellframeNodeFsBasedImpl.cpp
}


INCLUDEPATH += $$PWD
