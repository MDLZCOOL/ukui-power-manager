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
#ifndef UPM_POWERCHANGED_H
#define UPM_POWERCHANGED_H

#include <QObject>

#include "common.h"

class UpmPowerChanged : public QObject
{
    Q_OBJECT
public:
    explicit UpmPowerChanged(QObject *parent = nullptr);

private:
    void setPowerModePolicy();
    void setBatteryModePolicy();

private slots:
    void dealAcOnlineStateChanged(int, bool);
};

#endif // UPM_POWERCHANGED_H
