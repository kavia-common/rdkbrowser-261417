##########################################################################
# If not stated otherwise in this file or this component's Licenses.txt
# file the following copyright and licenses apply:
#
# Copyright 2016 RDK Management
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
##########################################################################

RDK_PROJECT_ROOT_PATH=$$(RDK_PROJECT_ROOT_PATH) 
isEmpty(RDK_PROJECT_ROOT_PATH) {
    error("RDK_PROJECT_ROOT_PATH not set")
}

defineTest(isQtModuleAvailable) {
    unset(module)
    module = $$1

    isEmpty(QT.$${module}.name): return(false)
    return(true)
}

isEqual(QT_MAJOR_VERSION, 5) {
    isQtModuleAvailable(webenginewidgets): DEFINES += ENABLE_QT_WEBENGINE
    contains(DEFINES, ENABLE_QT_WEBENGINE) {
        QT += webenginewidgets
    }

    isQtModuleAvailable(webkitwidgets): !contains(DEFINES,DISABLE_WEBKIT) {
        DEFINES += QT_WEBKIT_LIB
        QT += webkit
        QT += webkitwidgets
    }
    QT += network

    DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0
} else: !contains(DEFINES,DISABLE_WEBKIT) {
    DEFINES += QT_WEBKIT_LIB
    LIBS -= -lQtOpenGL -lQtWebKit
}

isQtModuleAvailable(opengl) {
    QT += opengl
} else: isEqual(QT_MAJOR_VERSION, 5):packagesExist(directfb) {
    # temp fix to add directfb dependency, otherwise it's crashed
    CONFIG *= link_pkgconfig
    PKGCONFIG += directfb
}
CONFIG  += qt
SOURCES += rdkbrowser.cpp GraphicsView.cpp Webview.cpp settingsmanager.cpp MouseMoveRefreshMonitor.cpp \
    FpsItem.cpp
HEADERS += GraphicsView.h Webview.h settingsmanager.h MouseMoveRefreshMonitor.h \
    FpsItem.h
DEFINES += USE_GENERIC_LOCALINPUT

exists(platform/intel/intel.pri) {
    include(platform/intel/intel.pri)
}
else:exists(platform/broadcom/broadcom.pri) {
    include(platform/broadcom/broadcom.pri)
}
else:exists(platform/rdkemulator/rdkemulator.pri) {
    include(platform/rdkemulator/rdkemulator.pri)
}
else:exists(platform/default/default.pri) {
    include(platform/default/default.pri)
}

#begin cef stuff
build_enable_cef {
    message(Building with CEF)
    DEFINES += USE_CEF
}

contains(DEFINES, USE_CEF) {
    exists($$(CEF_STAGE_DIR)/share/cefglue/cefglue.pri): include($$(CEF_STAGE_DIR)/share/cefglue/cefglue.pri)
# path for non-Yocto builds
    else: exists($$(CEF_STAGE_DIR)/cefglue/cefglue.pri): include($$(CEF_STAGE_DIR)/cefglue/cefglue.pri)
}
#end cef stuff

contains(DEFINES, USE_IARMBUS) {
    INCLUDEPATH += \
        $${RDK_PROJECT_ROOT_PATH}/iarmbus/core/include \
        $${RDK_PROJECT_ROOT_PATH}/iarmmgrs/generic/hal/include \
        $${RDK_PROJECT_ROOT_PATH}/iarmmgrs/generic/ir/include \
        $${RDK_PROJECT_ROOT_PATH}/iarmmgrs/generic/power/include
    LIBS+=-L$${RDK_PROJECT_ROOT_PATH}/iarmbus/install
    LIBS+=-L$${RDK_PROJECT_ROOT_PATH}/iarmmgrs/install/lib
    LIBS+=-L$${FSROOT}/usr/local/lib

    LIBS += -ldirect
    contains(DEFINES, IARMBUS_USES_FUSION) {
        LIBS += -lfusion
        LIBS += -lfusiondale
    }
    LIBS += -ldbus-1
    LIBS += -lIARMBus -lyajl
}

#qwebengine isn't supported by service manager yet
contains(DEFINES, ENABLE_SERVICEMANAGER) {
INCLUDEPATH += $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/helpers
INCLUDEPATH += $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/services
INCLUDEPATH += $${RDK_PROJECT_ROOT_PATH}/servicemanager/include

HEADERS += $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/servicemanager.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/service.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/servicewebacl.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/servicelistener.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/abstractservice.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/servicemanagerlogger.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/servicemanagernotifier.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/httpnetworkaccessmgr.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/services/devicesettingservice.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/services/homenetworkingservice.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/services/screencaptureservice.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/helpers/screencapture.h \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/include/helpers/jsonwriter.h \

SOURCES += $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/servicemanager.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/servicewebacl.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/abstractservice.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/servicemanagerlogger.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/servicemanagernotifier.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/httpnetworkaccessmgr.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/services/devicesettingservice.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/services/homenetworkingservice.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/services/screencaptureservice.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/helpers/screencapture.cpp \
           $${RDK_PROJECT_ROOT_PATH}/servicemanager/src/helpers/jsonwriter.cpp \
}

TARGET = rdkbrowser
