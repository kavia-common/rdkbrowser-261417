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
#include <QDateTime>
#include <QString>
#include <QPainter>
#include <QEvent>
#include <QDateTime>
#include <QRect>

#include "FpsItem.h"

//---------------------------------------------------------------------------------------------------------------------
FpsItem::FpsItem(QGraphicsScene& scene, bool forcedRepaint)
    : m_spinnerRotationAngle(0)
    , m_forcedRepaint(forcedRepaint)
    , m_shown(false)
    , m_lastTime()
    , m_numOfFrames(0)
    , m_lastFpsValue(0L)
    , m_scene(scene)
    , m_timer(&m_scene)
//---------------------------------------------------------------------------------------------------------------------
{
}

//---------------------------------------------------------------------------------------------------------------------
FpsItem::~FpsItem()
//---------------------------------------------------------------------------------------------------------------------
{
    hide();
}

//---------------------------------------------------------------------------------------------------------------------
void FpsItem::show()
//---------------------------------------------------------------------------------------------------------------------
{
    if (!m_shown)
    {
        m_scene.addItem(this);

        this->setZValue(m_scene.items().count());

        if (m_forcedRepaint)
        {
            m_scene.connect(&m_timer, SIGNAL(timeout()), &m_scene, SLOT(update()));

            m_timer.start(UPDATE_PERIOD_FOR_TARGET_FPS_MS);

            m_lastTime.start();
        }

        m_shown = true;
    }
}

//---------------------------------------------------------------------------------------------------------------------
void FpsItem::hide()
//---------------------------------------------------------------------------------------------------------------------
{
    if (m_shown)
    {
        if (m_forcedRepaint)
        {
            m_timer.stop();

            m_scene.disconnect(&m_timer, SIGNAL(timeout()), &m_scene, SLOT(update()));
        }

        m_scene.removeItem(this);

        m_shown = false;
    }
}

//---------------------------------------------------------------------------------------------------------------------
bool FpsItem::shown()
//---------------------------------------------------------------------------------------------------------------------
{
    return m_shown;
}

//---------------------------------------------------------------------------------------------------------------------
void FpsItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
//---------------------------------------------------------------------------------------------------------------------
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    updateFps();

    drawSpinners(painter, QString("%1 fps").arg( m_lastFpsValue ));
}

//---------------------------------------------------------------------------------------------------------------------
QRectF FpsItem::getScaledSpinner()
//---------------------------------------------------------------------------------------------------------------------
{
    QRectF scaledSpinner;

    QSize windowSize        = QSize(m_scene.width(), m_scene.height());
    QSizeF displayUpscale   = QSizeF(1.0L, 1.0L);

    // The offset[XY] is used to make sure that the spinners are translated
    // slightly up and to the left from the lower right corner of the screen. We need to
    // do a little math to make sure they're place far enough away from the corner
    // so that they don't rot    const static int NUM_SAMPLES = 10;ate offscreen
    float offsetX = 1.5f * displayUpscale.width();
    float offsetY = 1.5f * displayUpscale.height();

    // move to the lower right corner of the screen
    scaledSpinner.setX((windowSize.width() * displayUpscale.width()) - (SPINNER_SIZE * offsetX));
    scaledSpinner.setY((windowSize.height() * displayUpscale.height()) - (SPINNER_SIZE * offsetY));

    // Don't scale width and height by different values. We still want to draw
    // squares. Let's just take the smaller one.
    float scale = std::min<float>(displayUpscale.width(), displayUpscale.height());
    scaledSpinner.setWidth(SPINNER_SIZE * scale);
    scaledSpinner.setHeight(SPINNER_SIZE * scale);

    return scaledSpinner;
}

//---------------------------------------------------------------------------------------------------------------------
int FpsItem::getScaledFontSize()
//---------------------------------------------------------------------------------------------------------------------
{
    QSizeF displayUpscale = QSizeF(1.0L, 1.0L);

    return static_cast<int>(FONT_SIZE * displayUpscale.height());
}

//---------------------------------------------------------------------------------------------------------------------
void FpsItem::drawSpinners(QPainter *painter, QString fpsText)
//---------------------------------------------------------------------------------------------------------------------
{
    m_spinnerRotationAngle = (m_spinnerRotationAngle + 1) % 360;

    int spinnerFontSize = getScaledFontSize();

    QRectF spinner = getScaledSpinner();

    painter->save();

    painter->setPen(Qt::white);

    painter->setBrush(QBrush(Qt::NoBrush));

    QPointF center = spinner.center();

    QMatrix matrix;
    matrix.translate(center.x(), center.y()); // center of spinner
    matrix.rotate(m_spinnerRotationAngle / 2); // rotate about center
    matrix.translate(spinner.width() / -2, spinner.height() / -2); // upper left corner
    painter->setMatrix(matrix, false);
    painter->drawRect(0, 0, spinner.width(), spinner.height());

    matrix = QMatrix();
    matrix.translate(center.x(), center.y()); // center of spinner
    matrix.rotate(m_spinnerRotationAngle); // rotate about center
    matrix.translate(spinner.width() / -2, spinner.height() / -2); // upper left corner
    painter->setMatrix(matrix, false);
    painter->drawRect(0, 0, spinner.width(), spinner.height());

    painter->restore();
    painter->save();

    // Draw FPS string as white letters with black outline.
    // place text inside of spinners
    QRectF textRect(center.x() - (spinner.width() / 2),
                    center.y() - spinnerFontSize,
                    spinner.width(),
                    spinner.height() / 2);

    painter->setFont(QFont("Avenir", spinnerFontSize));

    // OUTLINE font style... (fake it !)
    painter->setPen(Qt::black);
    painter->drawText(textRect.adjusted( 1, 0, 1, 0), fpsText, QTextOption(Qt::AlignCenter));
    painter->drawText(textRect.adjusted(-1, 0,-1, 0), fpsText, QTextOption(Qt::AlignCenter));
    painter->drawText(textRect.adjusted( 0, 1, 0, 1), fpsText, QTextOption(Qt::AlignCenter));
    painter->drawText(textRect.adjusted( 0,-1, 0,-1), fpsText, QTextOption(Qt::AlignCenter));

    // NORMAL font style...
    painter->setPen (Qt::white);
    painter->drawText(textRect, fpsText, QTextOption(Qt::AlignCenter));
    painter->restore();
}

//---------------------------------------------------------------------------------------------------------------------
QRectF FpsItem::boundingRect() const
//---------------------------------------------------------------------------------------------------------------------
{
    return QRectF(0, 0, SPINNER_SIZE, SPINNER_SIZE);
}

//---------------------------------------------------------------------------------------------------------------------
void FpsItem::updateFps()
//---------------------------------------------------------------------------------------------------------------------
{
    m_numOfFrames++;

    if (m_lastTime.elapsed() > 1000L)
    {
        m_lastFpsValue   = m_numOfFrames / (m_lastTime.elapsed() / 1000L);

        m_numOfFrames    = 0;

        m_lastTime.start();
    }
}
