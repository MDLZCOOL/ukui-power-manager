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
#ifndef COMPATIBLEINTERFACE_H
#define COMPATIBLEINTERFACE_H

#include <QObject>
#include <QGSettings>
#include <QtDBus>
#include <QSettings>

#define BRIGHTNESS_SCHEMA  "org.ukui.power-manager"

class CompatibleInterface : public QObject
{
    Q_OBJECT
public:
    explicit CompatibleInterface(QObject *parent = nullptr);
    ~CompatibleInterface();

    void reduceBrightness();
    void restoreBrightness();
private:
    QGSettings *brightnesssettings;

    int m_brightnes;
    QDBusInterface *iface;
    QDBusInterface *interface;

signals:

};

#endif // COMPATIBLEINTERFACE_H
