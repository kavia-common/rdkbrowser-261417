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
#ifndef FPSITEM_H
#define FPSITEM_H

#include <QGraphicsScene>
#include <QGraphicsItem>
#include <QTimer>
#include <QRectF>


/**********************************************************************************************************************
 *
 * @brief The FpsWidget class
 *
 * Draws spinning rectangles to demonstrate that view is being updated.
 * Prints fps within rectangles centre.
 *
 **********************************************************************************************************************/
class FpsItem : public QGraphicsItem
{

public:
    /**
     * @brief FpsWidget
     *
     * @param scene - Scene
     * @param forcedRepaint - if enabled will send update events to scene to force item repaint.
     * This is important if we measure fps for static views.
     */
    FpsItem(QGraphicsScene& scene, bool forcedRepaint = true);

    ~FpsItem();

    /**
     * @brief Widget size
     */
    const static int SPINNER_SIZE = 120;

    /**
     * @brief Text font size
     */
    const static int FONT_SIZE = 18;

    /**
     * @brief The actual fps depends on 2 factors:
     * - [directly proportional] how often 'update'/'repaint' orWidg similar method is called
     * - [inversely proportional] how long it takes to 'update'/'repaint' or similar method to execute
     *
     * UI thread sends 'update'/'repaint' event only as response to changes on scene.
     * So if scene is not constantly changed, we will not get the potentially maximum FPS.
     * For this, we need to force scene to repaint itself as fast as possible.
     * It is often sufficient to check if we can reach fps recognisable for human eye: ~30 FPS.
     * Threfore, by default we set update interval 1000 / 30 in milliseconds.
     */
    const static int UPDATE_PERIOD_FOR_TARGET_FPS_MS = 30;

    /**
     * @brief Show the widget.
     */
    void show();

    /**
     * @brief Hide the widget.
     */
    void hide();

    /**
     * @brief Checks if the widget is shown.
     */
    bool shown();

protected:
    virtual void    paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget = 0);

    virtual QRectF  boundingRect() const;

private:
    QRectF  getScaledSpinner();
    int     getScaledFontSize();
    void    drawSpinners(QPainter *painter, QString fpsText);
    void    updateFps();

    int     m_spinnerRotationAngle;
    bool    m_forcedRepaint;
    bool    m_shown;
    QTime   m_lastTime;
    int     m_numOfFrames;
    long    m_lastFpsValue;

    QGraphicsScene&   m_scene;
    QTimer            m_timer;
};

#endif // FPSITEM_H
