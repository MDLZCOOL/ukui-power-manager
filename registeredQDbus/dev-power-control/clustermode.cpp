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

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDebug>
#include <QString>
#include <vector>

#include "clustermode.h"
//namespace fs = std::filesystem;

ClusterModeDevice::ClusterModeDevice(QObject *parent) : QObject(parent)
{
    m_powerConfigMap = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_CLUSTERMODE);
//    for (const auto& pair : m_powerConfigMap) {
//        qDebug() << pair.first << ":" << pair.second;
//    }
    printConfigMap();
    m_controlFile = CLUSTER_MODE_FILE;
    getDevicePowerInfo();
}

void ClusterModeDevice::getDevicePowerInfo()
{
    QDir deviceDir(CLUSTER_MODE_PATH);
    if(!deviceDir.exists()) {
        qDebug() << "ClusterModeDevice::getClusterModeDevicePowerInfo(): " << CLUSTER_MODE_PATH << "not exists .";
        return;
    }
    m_controlPath = CLUSTER_MODE_PATH;

    const QString tempDevicePath = m_controlPath + QString::fromStdString(CLUSTER_MODE_FILE);
    QFileInfo checkFile(tempDevicePath);
    if(checkFile.exists() && checkFile.isFile()) {
        qDebug() << "ClusterModeDevice::getClusterModeDevicePowerInfo(): " << "pcie_aspm device control file is exists: " << tempDevicePath;
        m_devicePowerInfo.push_back(new DevicePowerInfo("cluster_mode", m_controlPath, "cluster_mode", m_controlFile, this));
    }
}

bool ClusterModeDevice::setPowerStat(int deviceIndex, const QString &stat)
{

    // if (stat == "default" || stat == "performance" || stat == "powersave" || stat == "powersupersave") {
    //     if (deviceIndex < m_devicePowerInfo.count()) {
    //         return m_devicePowerInfo[deviceIndex]->setDevicePowerStat(stat);
    //     }
    // }
    // return false;
}

bool ClusterModeDevice::setAllDevicePowerStat(const QString &stat)
{
    qDebug() << "ClusterModeDevice::setAllDevicePowerStat: " << stat;
    if (stat == "0" || stat == "1" || stat == "2") {
        for (int i = 0; i < m_devicePowerInfo.count(); ++i) {
            m_devicePowerInfo[i]->setDevicePowerStat(stat);
        }
        return true;
    }
    return false;
}
