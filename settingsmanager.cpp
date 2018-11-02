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

#include "settingsmanager.h"

#include <QFile>
#include <QReadWriteLock>
#include <QSettings>
#include <QUrl>

static const QString INIFILE_USB("/tmp/usb/rdkbrowser.ini");
static const QString INIFILE_OPT("/opt/rdkbrowser.ini");
static const QString DEFAULT_URL("http://thirdptydevbox.sv.comcast.com/menu.html");

SettingsManager::SettingsManager()
{
}

// static
SettingsManager& SettingsManager::getInstance()
{
    static SettingsManager instance;
    return instance;
}

void SettingsManager::loadSettings()
{
    QString iniFile(INIFILE_USB);
    if (!QFile::exists(INIFILE_USB))
    {
        iniFile = INIFILE_OPT;
    }

    QWriteLocker(m_settingsLock.data());

    m_settings.reset(new QSettings(iniFile, QSettings::IniFormat));
}

void SettingsManager::beginGroup(const QString & prefix)
{
    QWriteLocker(m_settingsLock.data());

    m_settings->beginGroup(prefix);
}

void SettingsManager::endGroup()
{
    QWriteLocker(m_settingsLock.data());

    m_settings->endGroup();
}

QVariant SettingsManager::value(const QString & key, const QVariant & defaultValue) const
{
    QReadLocker(m_settingsLock.data());

    return m_settings->value(key, defaultValue);
}

QUrl SettingsManager::getURL() const
{
    return value("rdkbrowser/url", DEFAULT_URL).toUrl();
}
