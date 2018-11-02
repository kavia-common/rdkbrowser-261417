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
#ifdef QT_OPENGL_LIB
#include <QGLWidget>
#endif

#include "GraphicsView.h"
#include "settingsmanager.h"

#ifdef QT_OPENGL_LIB
class GLWidget: public QGLWidget
{
public:
    GLWidget(const QGLFormat& format, bool shouldAutoBufferSwap=true) : QGLWidget(format)
    {
        //give control over buffer swapping for proper mouse rendering
        setAutoBufferSwap(shouldAutoBufferSwap);
        grabMouse();
    }
};
#endif

GraphicsView::GraphicsView(QGraphicsScene * scene):QGraphicsView(scene)
#ifdef QT_OPENGL_LIB
  ,m_glWidget(NULL)
#endif
{
// Note:: Disabling Opengl Grpahics acceleration for entropic, we are having a lot
// of problem with graphcis and colors for entropic platform and qt 5.1
// in anycase this view contains only a webview. And webkit only has raster backend.
// it doesn't have a real opengl backend. It will be better if we remove it for all
// platforms
#ifdef QT_OPENGL_LIB
#if !defined(ENTROPIC_PLATFORM) || QT_VERSION < 0x050000
   bool enableMouseCursor = isMouseCursorEnabled();
   QGLFormat glFormat(QGL::NoDepthBuffer | //dont need depth buffer - scene renders back to front
                      QGL::NoStencilBuffer | //not needed either - could artifacts result?
                      QGL::NoSampleBuffers);//antialiasing really slow down the scene

   QGLWidget* viewport = new GLWidget(glFormat,!enableMouseCursor);
   setViewport(viewport);
   if(enableMouseCursor)
      m_glWidget = viewport;

   setViewportUpdateMode(QGraphicsView::FullViewportUpdate);//opengl only support full screen updates
#endif
#endif

   //hide scrollbars and window frame and run exclusively in fullscreen
   //because out custom gfxdriver cannot draw anything except the QGLWidget viewport
   setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
   setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
   setFrameStyle(0);
   setGeometry(sceneRect().toRect());
   showFullScreen();

   QObject::connect(this,SIGNAL(MafEventSig(unsigned int)),SLOT(mafEvent(unsigned int)));
}

void GraphicsView::MafEvent_cb(unsigned int key)
{
   emit MafEventSig(key);
}
void GraphicsView::mafEvent(unsigned int key)
{
  qDebug("I got a key %d",key);
}

void GraphicsView::paintEvent( QPaintEvent * event )
{
    QGraphicsView::paintEvent(event);

#ifdef QT_OPENGL_LIB
    //assure that buffer swapping is the last thing called
    //this is when the mouse will be drawn
    if(m_glWidget)
        m_glWidget->swapBuffers();
#endif
}

bool GraphicsView::isMouseCursorEnabled()
{
    SettingsManager& sm = SettingsManager::getInstance();
    sm.loadSettings();
    bool enableMouseCursor = sm.value("rdkbrowser/enableMouseCursor",true).toBool();

    return enableMouseCursor;
}

