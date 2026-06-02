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

#include <QFileInfo>
#include <QString>
#include <QTextStream>
#include <QDebug>
#include <QDir>
#include "devicepowerinfo.h"

DevicePowerInfo::DevicePowerInfo(const QString &devType,
                                 const QString &devPath,
                                 const QString &devName,
                                 const QString &controlFile,
                                 QObject *parent) :
    QObject(parent), m_devType(devType), m_devPath(devPath), m_devName(devName), m_controlFile(controlFile)
{
    m_powerControlFilePath = devPath + controlFile;

    QFile file(m_powerControlFilePath);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream textStream(&file);
        m_defaultPowerValue = textStream.readLine();
        m_currentPowerValue = m_defaultPowerValue;
        qDebug() << "get" << m_powerControlFilePath << " default value:" << m_defaultPowerValue;
        file.close();
    }
}

QString DevicePowerInfo::getDevType()
{
    return m_devType;
}

QString DevicePowerInfo::getDevicePath()
{
    return m_devPath;
}

QString DevicePowerInfo::getDeviceName()
{
    return m_devName;
}

QString DevicePowerInfo::getCurrentPowerStat()
{
    return m_currentPowerValue;
}

QString DevicePowerInfo::getDefaultPowerStat()
{
    return m_defaultPowerValue;
}

QStringList DevicePowerInfo::getAvailableGovernors()
{
    QString availableGovernorsPath = m_devPath + "available_governors";
    QFile file(availableGovernorsPath);
    QStringList governors;

    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream textStream(&file);
        QString content = textStream.readLine();
        if (!content.isEmpty()) {
            governors = content.split(' ', QString::SkipEmptyParts);
        }
        file.close();
        qDebug() << "DevicePowerInfo::getAvailableGovernors for" << m_devName << ":" << governors;
    } else {
        qWarning() << "Failed to open available_governors file:" << availableGovernorsPath;
    }

    return governors;
}

bool DevicePowerInfo::isGovernorSupported(const QString &governor)
{
    QStringList availableGovernors = getAvailableGovernors();
    return availableGovernors.contains(governor);
}
/**
 * @brief 根据设备驱动名匹配 governor 字符串
 * @param inputStr 格式：xx1-performance1+xx2-performance2+performance
 * @return 匹配到的后缀 或 默认无"-"的值
 */
QString DevicePowerInfo::getMatchedGovernorMax(const QString& inputStr)
{
    // ===================== 1. 按 + 分割字符串 =====================
    QStringList segmentList = inputStr.split('+', Qt::SkipEmptyParts);
    if (segmentList.isEmpty()) {
        return "";
    }

    // ===================== 2. 拼接 driver 符号链接路径 =====================
    QString driverLinkPath = QDir(m_devPath).filePath("device/driver");

    // ===================== 3. Qt 原生读取符号链接真实路径（替代 realpath） =====================
    QFile driverFile(driverLinkPath);
    QString realDriverPath = driverFile.symLinkTarget();  // ✅ 核心：直接读软链接目标

    if (realDriverPath.isEmpty()) {
        return "";
    }

    // ===================== 4. 提取驱动名（路径最后一段） =====================
    // 示例：/sys/bus/platform/drivers/phytium_nocfreq → phytium_nocfreq
    QString driverName = QDir(realDriverPath).dirName();

    // ===================== 5. 遍历匹配 =====================
    QString defaultGovernorMax;

    for (const QString& seg : segmentList) {
        int dashIndex = seg.indexOf('-');
        if (dashIndex > 0) {
            // 拆分前缀和后缀（只按第一个 - 拆分）
            QString prefix = seg.left(dashIndex).trimmed();
            QString suffix = seg.mid(dashIndex + 1).trimmed();

            // 匹配驱动名 → 直接返回
            if (prefix == driverName) {
                return suffix;
            }
        } else {
            // 记录默认值（无 - 的片段）
            defaultGovernorMax = seg.trimmed();
        }
    }

    // 无匹配，返回默认值
    return defaultGovernorMax;
}

unsigned long DevicePowerInfo::setFreqMaxFreqLevel(const QString path,const QString &level)
{
    // 读取可用频率
    QString availableFreqStr;
    bool readSuccess = UpmCommonFile::read(path,
                        FREQ_SCALING_AVAILABLE_FREQ, availableFreqStr);
    if (!readSuccess) {
        qInfo("no scaling_available_frequencies file node");
        return 0;
    }

    std::vector<unsigned long> frequencies;
    QStringList freqList = availableFreqStr.split(" ", QString::SkipEmptyParts);

    foreach (const QString &freq, freqList) {
        bool ok;
        unsigned long value = freq.toULong(&ok);
        if (ok) {
            frequencies.push_back(value);
            qDebug() << "freq:" << value;
        } else {
            qDebug() << "无效的频率值:" << freq;
        }
    }

    if (frequencies.empty()) {
        qWarning() << "setFreqMaxFreqLevel: no valid frequencies under" << path;
        return 0;
    }

    std::sort(frequencies.begin(), frequencies.end());
    unsigned long targetFreq = 0;
    if (level.compare("max", Qt::CaseInsensitive) == 0) {
        targetFreq = frequencies.back();
    } else if (level.compare("min", Qt::CaseInsensitive) == 0) {
        targetFreq = frequencies.front();
    } else if (level.compare("medium", Qt::CaseInsensitive) == 0) {
        size_t count = frequencies.size();
        //处理偶数个频率的情况
        if (count % 2 == 0) {
            size_t lowerMidIndex = (count / 2) - 1;
            size_t upperMidIndex = count / 2;
            //中间偏下的频率
            //targetFreq = frequencies[lowerMidIndex];
            //中间偏上的频率
            //targetFreq = frequencies[upperMidIndex];

            //接近两个中间值平均值的频率
            unsigned long midAvg = (frequencies[lowerMidIndex] + frequencies[upperMidIndex]) / 2;
            if (midAvg - frequencies[lowerMidIndex] <= frequencies[upperMidIndex] - midAvg) {
                targetFreq = frequencies[lowerMidIndex];
            } else {
                targetFreq = frequencies[upperMidIndex];
            }
        } else {
            //奇数个值时选择正中间的频率
            size_t midIndex = count / 2;
            targetFreq = frequencies[midIndex];
        }
    } else {
        qWarning() << "setFreqMaxFreqLevel: unknown level" << level << "under" << path;
        return 0;
    }

    if (targetFreq == 0) {
        qWarning() << "setFreqMaxFreqLevel: resolved zero frequency for level" << level << "under" << path;
        return 0;
    }

    qDebug() << "setFreqMaxFreqLevel -> targetFreq:" << targetFreq;
    return targetFreq;

    // if (frequencies.size() > 0) {
    //     bool ret = false;
    //     ret = UpmCommonFile::write(QString(CPU_DEVICES_FREQ_PATH).arg(m_cpuCoreId),
    //                      CPU_SCALING_MAX_FREQ, QString::number(targetFreq));
    //     if (ret) {
    //         qInfo() << "setCore:" << m_cpuCoreId << " MaxFreq to " <<targetFreq;
    //     }
    // }
}
bool DevicePowerInfo::setDevicePowerStat(const QString &stat)
{
    bool ret = false;
    QString targetValue;

    if (stat == "default" && getDevType() != "pcie_aspm") {
        targetValue = m_defaultPowerValue;
    } else {
        targetValue = stat;
    }

    if(m_currentPowerValue == targetValue) {
        return true;
    }

    // if (getDevType() == "dev_freq") {
    //     if (!isGovernorSupported(stat)) {
    //         qDebug() << getDeviceName() << " " << m_powerControlFilePath << " governor" << stat << "is not supported, available governors:" << getAvailableGovernors();
    //         return false;
    //     }
    // }

    if (stat == "default" && getDevType() != "pcie_aspm") {
        qInfo() << getDeviceName() << m_powerControlFilePath << "restore write " << m_defaultPowerValue << " type:" << getDevType();
        ret = UpmCommonFile::write(m_devPath, m_controlFile, m_defaultPowerValue);
        m_currentPowerValue = m_defaultPowerValue;
    } else if(getDevType() == "dev_freq"){
        qInfo() << getDeviceName() << m_powerControlFilePath << " write " << stat << " type:" << getDevType();
        QString defaultValue = getMatchedGovernorMax(stat);
        if (defaultValue.isEmpty()){
            return false;   
        }
        ret = UpmCommonFile::write(m_devPath, m_controlFile, defaultValue);
        m_currentPowerValue = defaultValue;
    }else if(getDevType() == "dev_freq_max"){
        qInfo() << getDeviceName() << m_powerControlFilePath << " write " << stat << " type:" << getDevType();
        QString defaultValue = getMatchedGovernorMax(stat);
        if (defaultValue.isEmpty()){
            return false;   
        }
        if (defaultValue == "max" || defaultValue == "medium" || defaultValue == "min") {
            unsigned long targetFreq = setFreqMaxFreqLevel(m_devPath, defaultValue);
            if (targetFreq > 0) {
                ret = UpmCommonFile::write(m_devPath, m_controlFile, QString::number(targetFreq));
                m_currentPowerValue = QString::number(targetFreq);
            } else {
                qWarning() << getDeviceName() << m_powerControlFilePath
                           << "skip max_freq write, invalid target frequency for level" << defaultValue;
                return false;
            }
        }
    }else if(stat == "off" && getDevType() == "keyboard_backlight"){
        ret = UpmCommonFile::write(m_devPath, m_controlFile, "0");
        m_currentPowerValue = stat;
    } else if((stat == "bind" || stat == "unbind") && getDevType() == "touch_screen"){
        ret = UpmCommonFile::write(m_devPath, stat, m_devName);
        m_currentPowerValue = stat;
    } else {
        qInfo() << getDeviceName() << m_powerControlFilePath << " write " << stat << " type:" << getDevType();
        ret = UpmCommonFile::write(m_devPath, m_controlFile, stat);
        m_currentPowerValue = stat;
    }

    return ret;
}
