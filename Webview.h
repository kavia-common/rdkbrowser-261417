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
#include <QGraphicsScene>
#include <QApplication>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QDateTime>
#include <QMetaType>

#if defined QT_WEBKIT_LIB
#include <QGraphicsWebView>
#include <QWebFrame>
#endif

#if defined ENABLE_QT_WEBENGINE
#include <QWebEngineView>
#endif

#if defined USE_CEF
#include "qcefwidget.h"
#endif

#if defined ENABLE_SERVICEMANAGER
#include "service.h"
#endif

#include "FpsItem.h"
#include "settingsmanager.h"

#define DEFAULT_SCENE_WIDTH 1280
#define DEFAULT_SCENE_HEIGHT 720

// Redirects JS console messages to stdout.
class JSLoggingWebPageCommon
{
public:
    virtual ~JSLoggingWebPageCommon();
    void setUserAgent(const QString& ua);
    QString userAgentForUrl(const QUrl&) const;

    static const QString ERROR_PAGE_URL;
    static const QString ERROR_HTML;

protected:
    virtual void javaScriptConsoleMessage(const QString& message, int lineNumber, const QString& sourceID);

    QString m_userAgent;
};

template <typename T>
class JSLoggingWebPage: public T, public JSLoggingWebPageCommon
{
public:
    explicit JSLoggingWebPage(QObject *parent = 0)
    :   T(parent)
    {}
};

template <typename T>
class WebViewBackend : public T
{

public:
    WebViewBackend(QGraphicsScene& scene, bool showFps)
        : m_fpsItem(scene)
    {
        if (showFps)
        {
            m_fpsItem.show();
        }
    }

private:
   FpsItem m_fpsItem;

   void keyPressEvent(QKeyEvent* ev)
   {
       bool handled = false;

       if ((handled = ((ev->key() == Qt::Key_R) && (ev->modifiers() & Qt::ControlModifier))))
       { 
               this->reload();
       }
       else if ((handled = ((ev->key() == Qt::Key_Y) && (ev->modifiers() & Qt::ControlModifier && ev->modifiers() & Qt::AltModifier))))
       {
               if (m_fpsItem.shown())
               {
                   m_fpsItem.hide();
               }
               else
               {
                   m_fpsItem.show();
               }
           
       }
       else if ((handled = ev->key() == Qt::Key_F5))
       {
           this->reload();
       }
       else if ((handled = ev->key() == Qt::Key_HomePage))
       {
           SettingsManager::getInstance().loadSettings();

           QUrl url = SettingsManager::getInstance().getURL();
           printf(" MENU being called load %s-------------\n", qPrintable(url.toString()));
           this->setUrl(url);
       }

       if (handled)
       {
           ev->accept();
           return;
       }

      T::keyPressEvent(ev);
   }
};

class WebViewInterface : public QObject
{
Q_OBJECT

public:
    WebViewInterface(QGraphicsScene *scene, const QApplication* app);

#ifdef USE_IARMBUS
    void IRkeyhandler(int keyCode, int keyType);
#endif

    void setMessage(QString& msg);

    virtual bool setPageProperty(const char* name, const QVariant& value) =0;

#if defined QT_WEBKIT_LIB
    virtual QNetworkAccessManager* getNetworkAccessManager() const =0;
    virtual QWebSettings* getSettings() const =0;
#endif

public slots:
    virtual void finishLoading(bool) =0;
    void showMessage();

signals:
    void exit();

protected:
    QGraphicsScene* m_scene;

private:
    QString m_msg;
};

template <typename ViewT, typename PageT>
class WebViewBase : public WebViewInterface
{
public:
    WebViewBase(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps)
    : WebViewInterface(scene, app)
    {
        m_view = new WebViewBackend<ViewT>(*m_scene, showFps);

        QObject::connect(m_view, SIGNAL(loadFinished(bool)), this, SLOT(finishLoading(bool)));

#if !defined USE_CEF
        JSLoggingWebPage<PageT>* xpage = new JSLoggingWebPage<PageT>(m_view);

        QString user_agent; // use default
        xpage->setUserAgent(user_agent);
        m_view->setPage(xpage);
#endif

        m_view->setFocus(); // fix RC key handling

        m_view->resize(DEFAULT_SCENE_WIDTH, DEFAULT_SCENE_HEIGHT);
        m_view->show();

        m_view->load(url);
    }

    ~WebViewBase()
    {
        delete m_view;
    }

#if defined QT_WEBKIT_LIB
    QNetworkAccessManager* getNetworkAccessManager() const { return NULL; }
    QWebSettings* getSettings() const { return NULL; }
#endif

    void finishLoading(bool ok)
    {
        qDebug() << "Finished Loading:" << qPrintable(getRequestedUrl().toString()) << " ok=" << ok;

        if (getRequestedUrl() == SettingsManager::getInstance().getURL())
        {
            showMessage();
        }
    }

private:
    virtual const QUrl getRequestedUrl() const=0;

protected:
    WebViewBackend<ViewT>* m_view;
};

#if defined QT_WEBKIT_LIB
class WebKitView : public WebViewBase<QGraphicsWebView, QWebPage>
{
public:
    WebKitView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps);
    virtual bool setPageProperty(const char* name, const QVariant& value);

    QNetworkAccessManager* getNetworkAccessManager() const;
    QWebSettings* getSettings() const;

private:
    const QUrl getRequestedUrl() const;
};
#endif

#if defined ENABLE_QT_WEBENGINE
class WebEngineView : public WebViewBase<QWebEngineView, QWebEnginePage>
{
public:
    WebEngineView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps);
    virtual bool setPageProperty(const char* name, const QVariant& value);

    void finishLoading(bool ok);

private:
    const QUrl getRequestedUrl() const;
    void loadErrorPageWebEngine();
};
#endif

#if defined USE_CEF
class QCEFPage;
class CefView : public WebViewBase<QCEFWidget,QCEFPage>
{
Q_OBJECT

public:
    CefView(QGraphicsScene *scene, const QApplication* app, const QUrl& url, bool showFps);

    virtual bool setPageProperty(const char* name, const QVariant& value) {return false;}

public slots:
    void finishLoading(bool ok, int httpStatusCode);
#if defined ENABLE_SERVICEMANAGER
    virtual void onServiceEvent(const QString& event, ServiceParams params, int messageId);
#endif

private:
    const QUrl getRequestedUrl() const;
    void loadErrorPageCef();
};
#endif

#ifdef USE_GENERIC_LOCALINPUT
class LocalInput
{
public:
    static LocalInput* getInstance(QGraphicsScene* scene = NULL, WebViewInterface* view = NULL);
    static void destroyInstance();
        LocalInput(QGraphicsScene* scene, WebViewInterface* view);
        bool Start();
        bool Process();
        bool Stop();
        static LocalInput* Instance();
#ifdef USE_IARMBUS
        static void keyProcessHandler(int keyType, int keyCode);
#endif
private:
        bool started;
        static LocalInput* instance;
        static QGraphicsScene* s_scene;
        static WebViewInterface* s_view;
};
#endif

