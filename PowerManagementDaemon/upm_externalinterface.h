/*
 * Copyright (C) 2023, KylinSoft Co., Ltd.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */
#ifndef UPM_EXTERNALINTERFACE_H
#define UPM_EXTERNALINTERFACE_H

#include <QObject>
#include "upm_lowpower.h"

#include "common.h"

enum class batterySaverState
{
    batterySaverOff = 0,
    batterySaverOn,
    batterySaverUnavailable
};


enum class powersave_level
{
    powersave_level_normal = 0,
    powersave_level_low,
    powersave_level_medium,
    powersave_level_high
};


class UpmExternalInterface : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.ukui.powerManager")
public:
    explicit UpmExternalInterface(QObject *parent = nullptr, UpmLowPower *plowerPower);

private slots:
    void dealBatterySaveSwitchChanged(QVariant);
    void dealAcOnlineStateChanged(int, bool);

    void dealUPowerDBusMessage(QDBusMessage msg);
    void dealPercentageLowMessage(bool state);
public slots:
    void SetBatterySaver(const int);
    int GetBatterySaver();
    int getPowersaveLevel();

signals:
    void PowerConfigChanged(QStringList);
    void powersaveLevelChanged(int);

private:
    int m_powersaveLevel;
    int m_currentPowerPolicy;
    bool m_batteryOnline;
    bool m_percentageLowState;
    UpmLowPower *m_plowerPower;
    QGSettings *m_powerGsettings;

    bool isOnBattery();
    void updatePowersaveLevel();
};

#endif // UPM_EXTERNALINTERFACE_H
