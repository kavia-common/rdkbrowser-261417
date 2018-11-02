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

#ifndef BROWSER_H
#define BROWSER_H

#include <QtGui>

#if (QT_VERSION >= QT_VERSION_CHECK(5, 0, 0))
# include <QtWebKitWidgets/QGraphicsWebView>
# include <QtWebKitWidgets/QWebFrame>
#else
# include <QGraphicsWebView>
# include <QWebFrame>
# include <QtWebKit/qwebview.h>
#endif

class QLineEdit;

class Browser : public QGraphicsWebView
{
Q_OBJECT

public:
    Browser(QGraphicsScene& scene, const QString& initial_url, bool is_video);
   void IRkeyhandler(int keyCode, int keyType);
   
public slots:
   void finishLoading(bool);
   
private slots:
    void loadEnteredURL();
    void scaleVideo();
    void quitApp();
    void onAnimate();

private:
    static QString constructVideoHtml(const QString& video_url);
    void startAnimation();
    void stopAnimation();
    float interpolate(float start, float end, float percentComplete);

    QGraphicsRectItem* m_webFrame;
    QLineEdit* m_urlEditor;
    QTimer m_animTimer;
    QTime m_animTime;
    int m_animLatchTime;
    QRectF m_animStartRect;
    QRectF m_animEndRect;
    QRectF m_largeRect;
    QRectF m_smallRect;
    float m_animDuration;
    float m_animFPS;
    bool m_animLarge;
    bool m_isVideo;
};

class GraphicsScene;
class LocalInput
{
public:
    static LocalInput* getInstance(QGraphicsScene* scene=NULL);
    static void destroyInstance();
        LocalInput(QGraphicsScene* scene);
        bool Start();
        bool Process();
        bool Stop();
        static LocalInput* Instance();
private:
        bool started;
        static LocalInput* instance;
};
#endif // BROWSER_H
