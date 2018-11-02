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
///
/// settingsmanager.h
///
/// SettingsManager loads and stores the settings for RDK Browser.
///

#ifndef SETTINGSMANAGER_H_
#define SETTINGSMANAGER_H_

#include <QScopedPointer>
#include <QVariant>

class QReadWriteLock;
class QSettings;
class QString;
class QUrl;

class SettingsManager
{
public:
    static SettingsManager& getInstance();

    void loadSettings();

    void beginGroup(const QString & prefix);
    void endGroup();
    QVariant value(const QString & key, const QVariant & defaultValue = QVariant()) const;

    QUrl getURL() const;

private:
    SettingsManager();
    SettingsManager(const SettingsManager& copy);
    SettingsManager& operator=(const SettingsManager& copy);

    QScopedPointer<QSettings> m_settings;
    QScopedPointer<QReadWriteLock> m_settingsLock;
};

#endif /* SETTINGSMANAGER_H_ */
