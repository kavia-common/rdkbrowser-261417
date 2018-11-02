/*
 * If not stated otherwise in this file or this component's Licenses.txt file the
 * following copyright and licenses apply:
 *
 * Copyright 2016 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
*/
#include <QtGui>
#include <QObject>
#include <QGraphicsView>
#include "MouseMoveRefreshMonitor.h"
#include "GraphicsView.h"
#ifdef USE_GENERIC_LOCALINPUT
#include "Webview.h"
#else
#include "localinput.h"
#endif
#include <QtGlobal>
#include <QNetworkProxy>
#include <QNetworkInterface>
#include "settingsmanager.h"

//service manager will not compile/link with current state of QWEBENGINE
#if defined ENABLE_SERVICEMANAGER
#include "servicemanager.h"
#include "homenetworkingservice.h"
#include "screencaptureservice.h"
#include "devicesettingservice.h"
#ifdef USE_DISPLAY_SETTINGS
#include "displaysettingsservice.h"
#endif
#endif

#if defined USE_CEF
#include "cefutilities.h"
#endif

#if defined ENABLE_SERVICEMANAGER
void registerServices();
#endif

#define DEFAULT_INTERFACE "eth2"
static const int COMCAST_WEBINSPECTOR_PORT = 9222;

class RdkProxy : public QNetworkProxyFactory
{
public:
   RdkProxy(QNetworkProxy& proxy);
   virtual QList<QNetworkProxy> queryProxy(const QNetworkProxyQuery & query);
   QNetworkProxy m_proxy;
};

RdkProxy::RdkProxy(QNetworkProxy& proxy)
: m_proxy(proxy)
{
}

QList<QNetworkProxy> RdkProxy::queryProxy(const QNetworkProxyQuery & query)
{
   QNetworkProxy proxy = QNetworkProxy(QNetworkProxy::NoProxy);
   QString host = query.url().host();
   if (host != "localhost" && host != "127.0.0.1")
   {
      proxy = m_proxy;
   }
   return QList<QNetworkProxy>() << proxy;
}

static void cleanup()
{
   LocalInput::destroyInstance();
}

int main(int argc, char **argv)
{
     QRectF sceneRect(0,0,DEFAULT_SCENE_WIDTH,DEFAULT_SCENE_HEIGHT);
     //QRectF sceneRect(0,0,DEFAULT_SCENE_WIDTH,100);
     QApplication app(argc, argv);
     QStringList args = app.arguments();

    bool enableQWebKit = false;
#if defined QT_WEBKIT_LIB
    enableQWebKit = true;
#endif

    bool enableCEF = false;
#if defined USE_CEF
    enableCEF = QFile::exists(QLatin1String("/opt/rdkbrowser.cef"));
#endif

    bool enableQWebEngine = false;
#if defined ENABLE_QT_WEBENGINE
    if(!enableQWebKit)
        enableQWebEngine = QFile::exists(QLatin1String("/opt/rdkbrowser.qwebengine"));
#endif

    QGraphicsScene scene;

    SettingsManager& sm = SettingsManager::getInstance();
    sm.loadSettings();
    sm.beginGroup("rdkbrowser");
    bool enableRemoteWebInspector = sm.value("enableRemoteWebInspector", false).toBool();
    bool enableBoxShadows = sm.value("enableBoxShadows", false).toBool();
    bool enableTiledBackingStore = sm.value("enableTiledBackingStore", false).toBool();
    bool enableMouseCursor = sm.value("enableMouseCursor",true).toBool();
    QString proxyHost = sm.value("httpProxyHost", QString()).toString();
    int proxyPort = sm.value("httpProxyPort", -1).toInt();
    sm.endGroup();
    QUrl iniurl = sm.getURL();
    bool showFps = false;

    //use standard linux proxy environment variable to set proxy for qwebengine or cef
    if (!enableQWebKit && !proxyHost.isEmpty() && proxyPort > 0)
    {
        QString proxyString = QString("http://") + proxyHost + QString(":") + QString::number(proxyPort);
        qputenv("http_proxy",proxyString.toUtf8());
        qputenv("https_proxy",proxyString.toUtf8());
    }

#if defined USE_CEF
    //note: CEF modifies argv
    if (!enableQWebKit && !enableQWebEngine)
        CEFUtilities::initializeCEF(argc,argv);
#endif

    QString url_str;
    for (int i = 0; i < args.length();i++)
    {
       QString currentArg = args[i];

       if(currentArg.contains("--path",Qt::CaseInsensitive))
       {
         int seperatorIndex = currentArg.indexOf("=");
         if(seperatorIndex >= 0)
           url_str = currentArg.right(currentArg.length() - (seperatorIndex+1));
       }
       else if (currentArg.contains("--showfps",Qt::CaseInsensitive))
       {
          showFps = true;
       }
       else if (currentArg ==  "-i") 
       {
          enableRemoteWebInspector = true;
       }
    }
    if (url_str.length() > 0 )
    {
       iniurl = QUrl(url_str);
    }
    qDebug() << "rdkbrowser url:" << iniurl << endl;

   //hopefully temporary until eglfs is fixed
   //this is needed to render the mouse properly
   if(enableMouseCursor)
   {
      qputenv("QT_QPA_EGLFS_DISABLE_BACKINGSTORE_FLUSH", "1");
   }


   scene.setSceneRect(sceneRect);
   QScopedPointer<GraphicsView> gv(new GraphicsView(&scene));
   QScopedPointer<WebViewInterface> view;

   if (enableCEF)
   {
#if defined USE_CEF
       view.reset(new CefView(&scene, &app, iniurl, showFps));
       qDebug() << "rendering with cef" << endl;
#endif
   }
   else if (enableQWebEngine)
   {
#if defined ENABLE_QT_WEBENGINE
        view.reset(new WebEngineView(&scene, &app, iniurl, showFps));
        qDebug() << "rendering with qwebengine" << endl;
#endif
   }
   else
   {
#if defined QT_WEBKIT_LIB
        view.reset(new WebKitView(&scene, &app, iniurl, showFps));
        qDebug() << "rendering with webkit" << endl;
#endif
   }

   if (view == NULL)
   {
       qFatal("Web view backend not found");
   }

   QObject::connect(&app, &QCoreApplication::aboutToQuit, cleanup);

   //hopefully temporary until eglfs is fixed
   //this will redraw the gl scene on every mouse move
   if(enableMouseCursor)
   {
      gv->setMouseTracking(true);
      MouseMoveRefreshMonitor *mouseMoveRefreshMonitor = new MouseMoveRefreshMonitor(gv->viewport());
      gv->viewport()->installEventFilter(mouseMoveRefreshMonitor);
   }

   //current QWebEngine doesn't support NetworkAccessManager yet
#if defined QT_WEBKIT_LIB
   if (enableQWebKit && !proxyHost.isEmpty() && proxyPort > 0)
   {
       QNetworkAccessManager* qnam =  view->getNetworkAccessManager();
       if (qnam)
       {
           QNetworkProxy proxy;
           proxy.setType(QNetworkProxy::HttpProxy);
           proxy.setHostName(proxyHost);
           proxy.setPort(proxyPort);
           RdkProxy* factory = new RdkProxy(proxy);
           qnam->setProxyFactory(factory);
       }
   }
#endif

   LocalInput::getInstance(&scene, view.data());

   //current QWebEngine doesn't support settings yet
#if defined QT_WEBKIT_LIB
   if (enableQWebKit)
   {
       QWebSettings * settings = view->getSettings();
       if (settings)
       {
           // Unconditionally-enabled settings
           settings->setAttribute(QWebSettings::PluginsEnabled,true);
           settings->setAttribute(QWebSettings::JavascriptEnabled,true);
           settings->setAttribute(QWebSettings::LinksIncludedInFocusChain,true);
           settings->setAttribute(QWebSettings::AcceleratedCompositingEnabled, true);
           settings->setAttribute(QWebSettings::DeveloperExtrasEnabled, true);
#if (QT_VERSION >= QT_VERSION_CHECK(4, 8, 0))
           settings->setAttribute(QWebSettings::WebGLEnabled, true);
#endif

           // Settings from settings manager
#ifdef QWEBKIT_CUSTOM_SETTINGS_ENABLED
           settings->setAttribute(QWebSettings::CSSBoxShadowsEnabled, enableBoxShadows);
#endif
           settings->setAttribute(QWebSettings::TiledBackingStoreEnabled, enableTiledBackingStore);
       }
       // Allow local storage
       QWebSettings::globalSettings()->setLocalStoragePath(QDesktopServices::storageLocation(QDesktopServices::DataLocation));
       QWebSettings::globalSettings()->setAttribute(QWebSettings::LocalStorageEnabled, true);

        // WKIT-286 - Increase size of WebKit's in-memory object cache
        // Default was 8MB; increase to 64MB.  Not configurable.
        unsigned int cacheTotalCapacity = 64 * 1024 * 1024;
        unsigned int cacheMinDeadCapacity = cacheTotalCapacity / 4;
        unsigned int cacheMaxDeadCapacity = cacheTotalCapacity / 2;
        QWebSettings::globalSettings()->setObjectCacheCapacities(cacheMinDeadCapacity, cacheMaxDeadCapacity, cacheTotalCapacity);
   }
#endif

   QString msg;
   QFile file("/version.txt");
   QByteArray line;
   if (file.open(QIODevice::ReadOnly | QIODevice::Text))
   {
      while (!file.atEnd())
      {
         line = file.readLine().trimmed();
         if (line.startsWith("imagename:"))
         {
            msg += "Version: " + line.split(':').at(1) + "<br>";
            break;
         }
      }
   }
   QString interface = DEFAULT_INTERFACE;
   QString address = "<not found>";
   QNetworkInterface iface = QNetworkInterface::interfaceFromName(interface);
   if (iface.isValid())
   {
      const QList<QNetworkAddressEntry> list = iface.addressEntries();
      for (int i = 0; i < list.size(); ++i)
      {
         if (list.at(i).ip().protocol() == QAbstractSocket::IPv4Protocol)
         {
            address = list.at(i).ip().toString();
         }
      }
   }
   msg += "Address: " + address;
   if (enableRemoteWebInspector)
   {
       if (enableQWebKit)
       {
           view->setPageProperty("_q_webInspectorServerPort", COMCAST_WEBINSPECTOR_PORT);
           msg.append(QString("<br>Remote web inspector enabled at http://%1:%2/")
                      .arg(address).arg(QString::number(COMCAST_WEBINSPECTOR_PORT)));
       }
       else
       {
#ifdef CEF_WEBINSPECTOR
           if (QCEFWidget::setRemoteDebugging(COMCAST_WEBINSPECTOR_PORT)) {
               msg.append(QString("<br>Remote web inspector enabled at http://%1:%2/")
                          .arg(address).arg(QString::number(COMCAST_WEBINSPECTOR_PORT)));
           }
#endif
       }
   }
   view->setMessage(msg);
   qDebug() << qPrintable(msg.replace("<br>","\n"));

   //current QWebEngine and CEF is not supported by service manager
#if defined ENABLE_SERVICEMANAGER
   if (!enableQWebEngine)
   {
       registerServices();
       ServiceManager::getInstance()->setGraphicsView(gv.data());
   }
#endif
    app.exec();

#if defined USE_CEF
    if (!enableQWebKit && !enableQWebEngine)
        CEFUtilities::shutdownCEF();
#endif
}

#if defined ENABLE_SERVICEMANAGER
void registerServices(void)
{
#ifdef USE_DISPLAY_SETTINGS
       ServiceStruct serviceStruct;
       serviceStruct.createFunction = &createDisplaySettingsService;
       serviceStruct.serviceName = DISPLAY_SETTINGS_SERVICE_NAME;
       ServiceManager::getInstance()->registerService(DISPLAY_SETTINGS_SERVICE_NAME, serviceStruct);
#endif
       ServiceStruct hnServiceStruct;
       hnServiceStruct.createFunction = &createHomeNetworkingService;
       hnServiceStruct.serviceName = HOME_NETWORKING_SERVICE_NAME;
       ServiceManager::getInstance()->registerService(HOME_NETWORKING_SERVICE_NAME, hnServiceStruct);

       ServiceStruct scrCapServiceStruct;
       scrCapServiceStruct.createFunction = &ScreenCaptureService::create;
       scrCapServiceStruct.serviceName = ScreenCaptureService::NAME;
       ServiceManager::getInstance()->registerService(ScreenCaptureService::NAME, scrCapServiceStruct);

       ServiceStruct deviceServiceStruct;
       deviceServiceStruct.createFunction = &createDeviceSettingService;
       deviceServiceStruct.serviceName = DEVICE_SETTING_SERVICE_NAME;
       ServiceManager::getInstance()->registerService(DEVICE_SETTING_SERVICE_NAME, deviceServiceStruct);

}
#endif
