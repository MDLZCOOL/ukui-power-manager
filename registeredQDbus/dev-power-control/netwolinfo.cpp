/*
 * Copyright 2025 KylinSoft Co., Ltd.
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

#include "netwolinfo.h"

NetWolInfo::NetWolInfo(QString name, QString type) : m_netWolName(name), m_devType(type)
{
    m_initialWOLStatus = getWOLStatus(name);
    m_currentStat = (m_initialWOLStatus == 0x20) ? "enabled" : "disabled";
    qDebug() << "NetWolInfo::NetWolInfo: name:" << name 
             << ", initialWOLStatus:" << QString("0x%1").arg(m_initialWOLStatus, 2, 16, QChar('0'))
             << ", currentStat:" << m_currentStat;
}

bool NetWolInfo::setNetWolStat(const QString &stat)
{
    qDebug() << QString("NetWolInfo::setNetWolStat stat : %1").arg(stat);
    
    unsigned int param;
    
    if (stat == "default") {
        param = m_initialWOLStatus;
        qDebug() << "NetWolInfo::setNetWolStat: restoring to initial status:" 
                 << QString("0x%1").arg(param, 2, 16, QChar('0'));
    } else if (stat == "enabled") {
        param = 0x20;
    } else if (stat == "disabled") {
        param = 0x00;
    } else {
        qDebug() << "NetWolInfo::setNetWolStat: invalid stat:" << stat;
        return false;
    }

    if(m_currentStat == stat && stat != "default") {
        qDebug() << QString("NetWolInfo::setNetWolStat m_currentStat is already %1").arg(stat);
        return false;
    }

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        qDebug() << "NetWolInfo::setNetWolStat: open socket failed";
        return false;
    }

    struct ethtool_wolinfo wol;
    memset(&wol, 0, sizeof(wol));


    wol.cmd = ETHTOOL_SWOL;
    wol.wolopts = param;

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, m_netWolName.toStdString().c_str(), IFNAMSIZ - 1);
    ifr.ifr_data = (char *)&wol;

    if (ioctl(fd, SIOCETHTOOL, &ifr) < 0) {
        qInfo() << "NetWolInfo::setNetWolStat::set wakeup mode failed, errno:" << errno;
        close(fd);
        return false;
    }

    close(fd);

    m_currentStat = stat;
    qInfo() << "setNetWolStat to " << stat;
    return true;
}

unsigned int NetWolInfo::getWOLStatus(const QString &netName)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        qDebug() << "NetWolInfo::getWOLStatus: open socket failed";
        return 0x00;  // 改为返回 0x00 (disabled)
    }

    struct ethtool_wolinfo wol;
    memset(&wol, 0, sizeof(wol));
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, netName.toStdString().c_str(), IFNAMSIZ - 1);
    ifr.ifr_data = (char *)&wol;

    wol.cmd = ETHTOOL_GWOL;
    if (ioctl(fd, SIOCETHTOOL, &ifr) < 0) {
        qDebug() << "NetWolInfo::getWOLStatus::get wakeup mode failed";
        close(fd);
        return 0x00;  // 改为返回 0x00 (disabled)
    }
    qDebug() << "NetWolInfo::getWOLStatus: " << QString("0x%1").arg(wol.wolopts, 2, 16, QChar('0'));
    close(fd); 
    return wol.wolopts;
}