/*
 * Copyright 2023 KylinSoft Co., Ltd.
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
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "upowerdbus.h"

UPowerDBus::UPowerDBus(QObject *parent) : QObject(parent)
{
    m_DBusInterface = new QDBusInterface("org.freedesktop.UPower",
                                         "/org/freedesktop/UPower",
                                         "org.freedesktop.DBus.Properties",
                                         QDBusConnection::systemBus());

    QDBusConnection::systemBus().connect("org.freedesktop.UPower",
                                         "/org/freedesktop/UPower",
                                         "org.freedesktop.DBus.Properties",
                                         "PropertiesChanged",
                                         this,
                                         SLOT(dealUPowerDBusMessage(QDBusMessage)));

    QDBusInterface dBusInterface("org.freedesktop.UPower",
                                 "/org/freedesktop/UPower",
                                 "org.freedesktop.UPower",
                                 QDBusConnection::systemBus());

    QDBusReply<QList<QDBusObjectPath>> reply = dBusInterface.call("EnumerateDevices");
    if (dBusInterface.isValid()) {
        for (QDBusObjectPath dBusObjectPath : reply.value()) {
            qDebug() << "dBusObjectPath:" << dBusObjectPath.path();
            if (dBusObjectPath.path().contains("battery_")) {
                m_batteryPathList << dBusObjectPath.path();
                qDebug() << "battery dBusObjectPath:" << dBusObjectPath.path();
            }
            if (dBusObjectPath.path().contains("line_power_")){
                m_linePowerPathList << dBusObjectPath.path();
                qDebug() << "line_power dBusObjectPath:" << dBusObjectPath.path();
            }
        }
    }

    initDeviceInfo();
}

UPowerDBus::~UPowerDBus()
{
    delete m_DBusInterface;
}

void UPowerDBus::initDeviceInfo()
{
    QDBusMessage msg = m_DBusInterface->call("GetAll", "org.freedesktop.UPower");

    if (msg.type() == QDBusMessage::ReplyMessage) {
        const QDBusArgument &dbusArgs = msg.arguments().at(0).value<QDBusArgument>();
        QMap<QString, QVariant> map;
        dbusArgs >> map;

        m_hasLid = map.value(QString("LidIsPresent")).toBool();

        m_lidIsClosed = map.value(QString("LidIsClosed")).toBool();

        m_batteryOnline = map.value(QString("OnBattery")).toBool();

        m_upowerDaemonVersion = map.value(QString("DaemonVersion")).toString();
    }
}

void UPowerDBus::dealLidClosedMessage(bool value)
{
    if (m_lidIsClosed != value) {
        m_lidIsClosed = value;
        Q_EMIT lidStateChanged(m_lidIsClosed);
    }
}

void UPowerDBus::dealBatteryOnlineMessage(bool value)
{
    if (m_batteryOnline != value) {
        m_batteryOnline = value;
        Q_EMIT batteryOnlineStateChanged(m_batteryOnline);
    }
}

void UPowerDBus::dealUPowerDBusMessage(QDBusMessage msg)
{
    const QDBusArgument &dbusArgs = msg.arguments().at(1).value<QDBusArgument>();
    QMap<QString,QVariant> map;
    dbusArgs >> map;

    if (map.contains("LidIsClosed")) {
        dealLidClosedMessage(map.value(QString("LidIsClosed")).toBool());
    }
    if (map.contains("OnBattery")) {
        dealBatteryOnlineMessage(map.value(QString("OnBattery")).toBool());
    }
}

bool UPowerDBus::hasLid()
{
    return m_hasLid;
}

bool UPowerDBus::getLidClosedState()
{
    return m_lidIsClosed;
}

bool UPowerDBus::getBatteryOnlineState()
{
   return m_batteryOnline;
}

QString UPowerDBus::getUpowerDaemonVersion()
{
    return m_upowerDaemonVersion;
}

QStringList UPowerDBus::getBatteryPathList()
{
    return m_batteryPathList;
}

QStringList UPowerDBus::getLinePowerPathList()
{
    return m_linePowerPathList;
}
