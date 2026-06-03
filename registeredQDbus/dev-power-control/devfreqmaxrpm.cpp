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
#include <QFileInfo>
#include <QDebug>
#include "devfreqmaxrpm.h"

DevFreqMaxRpm::DevFreqMaxRpm(QObject *parent) : QObject(parent)
{
    m_powerConfigMap = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_DEVFREQMAX);
    printConfigMap();
    m_controlFile = DEV_FREQMAX_FILE;
    getDevicePowerInfo();
}

void DevFreqMaxRpm::getDevicePowerInfo()
{
    QDir deviceDir(DEV_FREQMAX_PATH);
    if(!deviceDir.exists()) {
        return;
    }

    QStringList deviceDirs = deviceDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (int i = 0; i < deviceDirs.size(); ++i) {
        QString devicePath = DEV_FREQMAX_PATH + deviceDirs.at(i);
        if (!devicePath.isEmpty() && devicePath.back() != '/') {
            devicePath += "/";
        }

        const QString tempDevicePath = devicePath + QString::fromStdString(DEV_FREQMAX_FILE);
        QFileInfo checkFile(tempDevicePath);
        if(checkFile.exists() && checkFile.isFile()) {
            QString devName = deviceDirs.at(i);
            qDebug() << "DevFreqMaxRpm::getDevicePowerInfo(): " << "dev_freq device control file is exists: " << tempDevicePath;
            m_devicePowerInfo.push_back(new DevicePowerInfo("dev_freq_max", devicePath, devName, m_controlFile, this));
        }
    }
}

bool DevFreqMaxRpm::setPowerStat(int deviceIndex, const QString &stat)
{

    // if (stat == "powersave" || stat == "simple_ondemand") {
    //     if (deviceIndex < m_devicePowerInfo.count()) {
    //         return m_devicePowerInfo[deviceIndex]->setDevicePowerStat(stat);
    //     }
    // }
    // return false;
}

bool DevFreqMaxRpm::setAllDevicePowerStat(const QString &stat)
{
    qDebug() << "DevFreqMaxRpm::setAllDevicePowerStat: " << stat;
    //if (stat == "powersave" || stat == "simple_ondemand" || stat == "performance" || stat == "userspace") 
    {
        for (int i = 0; i < m_devicePowerInfo.count(); ++i) {
            m_devicePowerInfo[i]->setDevicePowerStat(stat);
        }
        return true;
    }
    return false;
}
