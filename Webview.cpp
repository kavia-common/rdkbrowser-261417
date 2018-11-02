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
#include "Webview.h"

#ifdef USE_IARMBUS
#include "libIBus.h"
#include "libIBusDaemon.h"
#include "irMgr.h"

#ifdef __cplusplus
extern "C" {
#include "comcastIrKeyCodes.h"
}
#endif
#endif

#if defined ENABLE_SERVICEMANAGER
#include "servicemanager.h"
#endif

const QString JSLoggingWebPageCommon::ERROR_PAGE_URL("http://localhost:8082/errorPage.html");
const QString JSLoggingWebPageCommon::ERROR_HTML(QString("<html><head><title>Redirect</title><meta http-equiv=\"refresh\" content=\"0; url=") + ERROR_PAGE_URL + QString("\" /></head></html>"));

JSLoggingWebPageCommon::~JSLoggingWebPageCommon()
{
}

void JSLoggingWebPageCommon::setUserAgent(const QString& ua)
{
    m_userAgent = ua;
}

QString JSLoggingWebPageCommon::userAgentForUrl(const QUrl&) const
{
    if (m_userAgent.isEmpty())
        return "Mozilla/5.0 (Unknown; Linux i686) AppleWebKit/537.21 (KHTML, like Gecko) NativeXREReceiver"; // same as in receiver

    return m_userAgent;
}

void JSLoggingWebPageCommon::javaScriptConsoleMessage(const QString& message, int lineNumber, const QString& sourceID)
{
    QString filestr(" ");
    if (!sourceID.isEmpty())
        filestr = "[" + sourceID + ":" + QString::number(lineNumber) + "] ";
    qDebug().nospace() << qPrintable(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
        << " [JS Console]" << qPrintable(filestr) << qPrintable(message);
}

WebViewInterface::WebViewInterface(QGraphicsScene *scene, const QApplication* app)
: m_scene(scene)
{
    QObject::connect(this, SIGNAL(exit()), app, SLOT(quit()));
}

void WebViewInterface::setMessage(QString& msg)
{
    m_msg = msg;
}

/**************************************************************************
 * IRkeyhandler :: this attempts to duplicatd the remote control
 * keymappings done in native receiver.  There, the keys are mapped
 * multiple times: first to strings (like CHANNEL_UP, PAGE_DOWN,
 * etc.) and and then later to the Qt::Key codes for the matching
 * keyboard keys.
 *
 * Here we used just a single mapping, directly to the Qt::Keys.
 * Alphanumeric keys also have a text symbol.
 *************************************************************************/
#ifdef USE_IARMBUS
void WebViewInterface::IRkeyhandler(int keyCode, int keyType)
{
    if(!m_scene)
        return;

    Qt::Key qtkey = Qt::Key_unknown;
    QString text = "";

    switch(keyCode)
    {
        case KED_DIGIT0:
            qtkey = Qt::Key_0; text = "0";
            break;
        case KED_DIGIT1:
            qtkey = Qt::Key_1; text = "1";
            break;
        case KED_DIGIT2:
            qtkey = Qt::Key_2; text = "2";
            break;
        case KED_DIGIT3:
            qtkey = Qt::Key_3; text = "3";
            break;
        case KED_DIGIT4:
            qtkey = Qt::Key_4; text = "4";
            break;
        case KED_DIGIT5:
            qtkey = Qt::Key_5; text = "5";
            break;
        case KED_DIGIT6:
            qtkey = Qt::Key_6; text = "6";
            break;
        case KED_DIGIT7:
            qtkey = Qt::Key_7; text = "7";
            break;
        case KED_DIGIT8:
            qtkey = Qt::Key_8; text = "8";
            break;
        case KED_DIGIT9:
            qtkey = Qt::Key_9; text = "9";
            break;
        case KED_BACK:
            qtkey = Qt::Key_Backspace;
            break;
        case KED_ARROWRIGHT:
            qtkey = Qt::Key_Right;
            break;
        case KED_ARROWLEFT:
            qtkey = Qt::Key_Left;
            break;
        case KED_ARROWUP:
            qtkey = Qt::Key_Up;
            break;
        case KED_ARROWDOWN:
            qtkey = Qt::Key_Down;
            break;
        case KED_SELECT:
        case KED_ENTER:
        case KED_OK:
            qtkey = Qt::Key_Return;
            break;
        case KED_MENU:
            qtkey = Qt::Key_HomePage;
            break;
        case KED_EXIT:
            emit exit();
            break;
        case KED_PLAY:
            qtkey = Qt::Key_MediaTogglePlayPause;
            break;
        case KED_PAUSE:
            qtkey = Qt::Key_MediaTogglePlayPause;
            break;
        case KED_STOP:
            qtkey = Qt::Key_MediaStop;
            break;
        case KED_FASTFORWARD:
            qtkey = Qt::Key_AudioForward;
            break;
        case KED_REWIND:
            qtkey = Qt::Key_AudioRewind;
            break;
        case KED_CHANNELUP:
            qtkey = Qt::Key_MediaNext;
            break;
        case KED_CHANNELDOWN:
            qtkey = Qt::Key_MediaPrevious;
            break;
        case KED_PAGEDOWN:
            qtkey = Qt::Key_PageDown;
            break;
        case KED_PAGEUP:
            qtkey = Qt::Key_PageUp;
            break;
        case KED_LAST:
            qtkey = Qt::Key_Backspace;
            break;
        case KED_KEYA:
            qtkey = Qt::Key_Yellow;
            break;
        case KED_KEYB:
            qtkey = Qt::Key_Blue;
            break;
        case KED_KEYC:
            qtkey = Qt::Key_Red;
            break;
        case KED_KEYD:
            qtkey = Qt::Key_Green;
            break;
        default:
            break;
    }

    if(qtkey != Qt::Key_unknown)
    {
        QKeyEvent* keyEvent = new QKeyEvent(keyType == KET_KEYUP ? QEvent::KeyRelease : QEvent::KeyPress,
                                            qtkey,
                                            Qt::NoModifier,
                                            text,
                                            keyType == KET_KEYREPEAT);
        // post key is thread-safe. app will delete key. key will be processed on main app thread
        QApplication::postEvent(m_scene, keyEvent);
    }
    else
    {
        qDebug() << "Unsupported RC key: " << keyCode;
    }
}
#endif // USE_IARMBUS

void WebViewInterface::showMessage()
{
    if (!m_msg.isEmpty())
    {
        QGraphicsTextItem* text = new QGraphicsTextItem();
        text->setHtml("<p style='background:black; color:yellow; font-size:18px;'>" + m_msg + "</p>");
        text->setPos(m_scene->width() - text->boundingRect().width(),
                m_scene->height() - (text->boundingRect().height()) - 30);
        m_scene->addItem(text);
        QTimer::singleShot(10000, text, SLOT(deleteLater()));
    }
}

#if defined QT_WEBKIT_LIB
template <>
class JSLoggingWebPage<QWebPage>: public QWebPage, public JSLoggingWebPageCommon
{
public:
    explicit JSLoggingWebPage(QObject *parent = 0)
    :   QWebPage(parent)
    {
        // Initialize the page in the same way
        // as it's done in QGraphicsView::page().
        QPalette palette = QApplication::palette();
        palette.setBrush(QPalette::Base, QColor::fromRgbF(0, 0, 0, 0));
        setPalette(palette);
    }

    bool supportsExtension(Extension extension) const { if (extension == QWebPage::ErrorPageExtension) { return true; } return false; }
    bool extension(Extension extension, const ExtensionOption *option, ExtensionReturn *output)
    {
        //Don't try to load the error page if we already tried and failed (this avoids an infinite error page loop)
        if (extension != QWebPage::ErrorPageExtension || mainFrame()->requestedUrl() == ERROR_PAGE_URL)
            return false;
        const ErrorPageExtensionOption* info = static_cast<const ErrorPageExtensionOption*>(option);
        ErrorPageExtensionReturn* errorPage = static_cast<ErrorPageExtensionReturn*>(output);
        qDebug() << "Error:" << qPrintable(info->errorString);
        errorPage->content = ERROR_HTML.toUtf8();
        QMetaObject::invokeMethod(parent(), "showMessage", Qt::QueuedConnection);
        return true;
    }

    QString userAgentForUrl(const QUrl& url) const
    {
        return JSLoggingWebPageCommon::userAgentForUrl(url);
    }

    void javaScriptConsoleMessage(const QString& msg, int line, const QString& src)
    {
        JSLoggingWebPageCommon::javaScriptConsoleMessage(msg, line, src);
    }
};

WebKitView::WebKitView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps)
: WebViewBase(scene, app, url, showFps)
{
    m_scene->addItem(m_view);

    m_view->page()->mainFrame()->setScrollBarPolicy(Qt::Horizontal,Qt::ScrollBarAsNeeded);
    m_view->page()->mainFrame()->setScrollBarPolicy(Qt::Vertical,Qt::ScrollBarAsNeeded);

#if defined ENABLE_SERVICEMANAGER
    ServiceManager::getInstance()->addGraphicsWebView(m_view);
#endif
}

bool WebKitView::setPageProperty(const char* name, const QVariant& value)
{
    return m_view->page()->setProperty(name, value);
}

QNetworkAccessManager* WebKitView::getNetworkAccessManager() const
{
    return m_view->page()->networkAccessManager();
}

QWebSettings* WebKitView::getSettings() const
{
    return m_view->settings();
}

const QUrl WebKitView::getRequestedUrl() const
{
    return m_view->page()->mainFrame()->requestedUrl();
}
#endif

#if defined ENABLE_QT_WEBENGINE
WebEngineView::WebEngineView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps)
: WebViewBase(scene, app, url, showFps)
{
    m_scene->addWidget(m_view);
}

bool WebEngineView::setPageProperty(const char* name, const QVariant& value)
{
    return m_view->page()->setProperty(name, value);
}

void WebEngineView::finishLoading(bool ok)
{
    WebViewBase::finishLoading(ok);

    //webengine currently doesn't contain errorPage functionality like webkit
    //so loading our custom error page when the page fails to load is the closest
    //we can get without modding qt
    if (!ok)
    {
        loadErrorPageWebEngine();
    }
}

const QUrl WebEngineView::getRequestedUrl() const
{
    return m_view->page()->requestedUrl();
}

void WebEngineView::loadErrorPageWebEngine()
{
   //Don't try to load the error page if we already tried (this avoids an infinite error page loop)
    if (getRequestedUrl() != JSLoggingWebPageCommon::ERROR_PAGE_URL)
    {
        m_view->load(JSLoggingWebPageCommon::ERROR_PAGE_URL);
        showMessage();
    }
}
#endif

#if defined USE_CEF

#ifdef CEF_PROXY_MAP
class CWebViewProxyMap : public CEFProxyMap
{
public:
    CWebViewProxyMap() { m_httpProxy = qgetenv("http_proxy"); }
    void Update(const QString& data) { Q_UNUSED(data); }
    const QString GetProxyForURL(const QString& url) { Q_UNUSED(url); return m_httpProxy; }
private:
    QString m_httpProxy;
};
#endif // CEF_PROXY_MAP

CefView::CefView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps)
: WebViewBase(scene, app, url, showFps)
{
    m_scene->addWidget(m_view);
    m_view->setFocus();

    // CEF's loadFinished signal includes the httpStatusCode, so connect that here.
    QObject::connect(m_view, SIGNAL(loadFinished(bool, int)), this, SLOT(finishLoading(bool, int)));

#if defined ENABLE_SERVICEMANAGER
    ServiceManager::getInstance()->addGraphicsWebView(m_view);
#endif

#ifdef CEF_PROXY_MAP
    CWebViewProxyMap *proxyMap = new CWebViewProxyMap();
    m_view->setProxyMap(proxyMap);
#endif // CEF_PROXY_MAP
}

void CefView::finishLoading(bool ok, int httpStatusCode)
{
    WebViewBase::finishLoading(ok);

    //webengine currently doesn't contain errorPage functionality like webkit
    //so loading our custom error page when the page fails to load is the closest
    //we can get without modding qt
    if (!ok)
    {
        loadErrorPageCef();
    }
}

const QUrl CefView::getRequestedUrl() const
{
    return m_view->requestedUrl();
}

void CefView::loadErrorPageCef()
{
   //Don't try to load the error page if we already tried (this avoids an infinite error page loop)
    if (getRequestedUrl() != JSLoggingWebPageCommon::ERROR_PAGE_URL)
    {
        m_view->load(JSLoggingWebPageCommon::ERROR_PAGE_URL);
        showMessage();
    }
}

#if defined ENABLE_SERVICEMANAGER
void CefView::onServiceEvent(const QString& event, ServiceParams params, int messageId)
{
    qDebug("Got Event <%s>!", qPrintable(event));

    QHashIterator<QString, QVariant> i(params);
    while (i.hasNext()) {
        i.next();
        qDebug("key<%s> value<%s>", qPrintable(i.key()), qPrintable(i.value().toString()));
    }
    params["messageId"] = messageId;

    m_view->serviceMessageResponse(params, params);
}
#endif // ENABLE_SERVICEMANAGER
#endif // defined USE_CEF

#ifdef USE_GENERIC_LOCALINPUT
#ifdef USE_IARMBUS
static void _evtHandler(const char *owner, IARM_EventId_t eventId, void *data, size_t len);
#endif

LocalInput* LocalInput::instance = NULL;
QGraphicsScene* LocalInput::s_scene = NULL;
WebViewInterface* LocalInput::s_view = NULL;

LocalInput::LocalInput(QGraphicsScene* scene, WebViewInterface* view)
: started(false)
{
    s_scene = scene;
    s_view = view;

    Start();
}

LocalInput* LocalInput::getInstance(QGraphicsScene* scene, WebViewInterface* view)
{
    if (NULL == instance)
    {
        if (NULL == scene)
        {
            // This wont come in normal scenario
            printf("Instance not created since scene is NULL\n");
        }
        else
        {
            instance = new LocalInput(scene, view);
        }
    }
    return instance;
}

void LocalInput::destroyInstance()
{
    if (instance)
    {
        instance->Stop();
        delete instance;
        instance = NULL;
    }
}

/******************************************************************* 
 *Create an instance and registered with the IARM module for
 *listening the IR EVENT 
 ******************************************************************/
bool LocalInput::Start()
{
#ifdef USE_IARMBUS
#ifdef IARM_USE_DBUS
    char Init_Str[] = "RDK_Browser";
#else
    char Init_Str[] = "RDK Browser";
#endif
    IARM_Bus_Init(Init_Str);
    IARM_Bus_Connect();
    IARM_Bus_RegisterEventHandler(IARM_BUS_IRMGR_NAME, IARM_BUS_IRMGR_EVENT_IRKEY, _evtHandler);
#endif
    LocalInput::instance = this;
    started = true;
    return true;
}


bool LocalInput::Stop()
{
  
    if(started)
    {
        started = false;

     //   printf("localinput: stopping\n");
        /* Release the Resource Focus when terminating the Receiver.
           Also do it at the end to avoid reacquiring the focus */
        //UIDev_UnRegisterEventHandler((UIDev_EventId_t)UIDEV_EVENT_CARD_FWDNLD); TODO: This event is not available from new IARM yet
      #ifdef USE_IARMBUS
        IARM_Bus_Disconnect();
        IARM_Bus_Term();
      #endif
        printf( "IARM disconnectd successfully");
    }
    return true;
}

#ifdef USE_IARMBUS
/***************************************************************
 * keyProcessHandler : Check the keytype event and status
 **************************************************************/
void LocalInput::keyProcessHandler(int keyType, int keyCode)
{
    if (!s_scene)
        return;
    switch (keyType) {
        case KET_KEYDOWN:
            s_view->IRkeyhandler(keyCode, keyType);
            break;
        case KET_KEYUP:
            // Vadim: re-enabled this to fix ENTER key on Youtube (XG1).
            s_view->IRkeyhandler(keyCode, keyType);
            break;
        case KET_KEYREPEAT:
            s_view->IRkeyhandler(keyCode, keyType);
            break;
        default:
            /* HONG: TBD: Support for mouse and keypad */
            break;
    }
}

/***************************************************************
 * evtHandler for different type of iarm event
 **************************************************************/
void _evtHandler(const char *owner, IARM_EventId_t eventId, void *data, size_t len)
{
    Q_UNUSED(len)
    if (strcmp(owner, IARM_BUS_IRMGR_NAME)  == 0)
    {
        switch (eventId) {
            case IARM_BUS_IRMGR_EVENT_IRKEY:
            {
                IARM_Bus_IRMgr_EventData_t *irEventData = (IARM_Bus_IRMgr_EventData_t*)data;
                int keyCode = irEventData->data.irkey.keyCode;
                int keyType = irEventData->data.irkey.keyType;
                printf("Receiver Get IR Key (%x, %x) From IR Manager\r\n", keyCode, keyType);
                LocalInput::keyProcessHandler(keyType, keyCode);
            }
                break;
            default:
                break;
        }
    }
}
#endif // USE_IARMBUS
#endif
