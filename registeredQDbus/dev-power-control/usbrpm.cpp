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

#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QProcess>
#include <QDebug>
#include <QThread>
#include "usbrpm.h"

#include <iostream>

UsbRpmDevice::UsbRpmDevice(QObject *parent) : QObject(parent)
{
    m_powerConfigMap = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_USBRPM);
    m_devFilterRulesMap = UpmCustomHardwareConfig::self()->getConfig(FILTER_USB_CLASS);
    m_devIgnoreListMap = UpmCustomHardwareConfig::self()->getConfig(IGNORE_USB_DEV);
    printConfigMap();
    m_controlFile = QString("/power/control");
    getDevicePowerInfo();
}

int UsbRpmDevice::getDeviceNum() const
{
    return m_usbDevices.count();
}

void UsbRpmDevice::getDevicePowerInfo()
{
    QDir deviceDir(USB_DEVICE_PATH);
    if (!deviceDir.exists()) {
        return;
    }

    QStringList deviceDirs = deviceDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (int i = 0; i < deviceDirs.size(); ++i) {
        QString devPath = USB_DEVICE_PATH + deviceDirs.at(i);
        if (true == deviceHasRuntimePM(devPath)) {
            QString devName = getUsbDeviceName(devPath);
            QVector<UsbDeviceType> devTypes = detectUsbDeviceTypes(devPath);
            qDebug() << "Usbdevice: adding device with Runtime PM:" << devName << "at" << devPath;
            DevicePowerInfo *powerInfo = new DevicePowerInfo("usb", devPath, devName, m_controlFile, this);
            m_usbDevices.push_back(UsbDeviceInfo(powerInfo, devTypes));
        }
    }
}

bool UsbRpmDevice::deviceHasRuntimePM(const QString &devPath)
{
    QFile control(devPath + m_controlFile);
    if (!control.exists()) {
        return false;
    }

    QFile pmFile(devPath + "/power/runtime_suspended_time");
    if (pmFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        ulong v = pmFile.readLine().toULong();
        pmFile.close();
        if (v) return true;
    }

    pmFile.setFileName(devPath + "/power/runtime_active_time");
    if (pmFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        ulong v = pmFile.readLine().toULong();
        pmFile.close();
        if (v) return true;
    }

    return false;
}

QString UsbRpmDevice::getUsbDeviceName(const QString &devPath)
{
    QFile f(devPath + "/product");
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString name = f.readLine();
        f.close();
        return name.remove('\n');
    }
    // 兜底用目录名
    return QFileInfo(devPath).fileName();
}

QVector<UsbDeviceType> UsbRpmDevice::detectUsbDeviceTypes(const QString &devicePath)
{
    QDir mainDir(devicePath);
    if (!mainDir.exists()) {
        return {UsbDeviceType::Unknown};
    }

    QStringList filters;
    filters << "*:*";
    mainDir.setNameFilters(filters);
    mainDir.setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    QStringList subDevNames = mainDir.entryList();

    if (subDevNames.isEmpty()) {
        return {UsbDeviceType::Unknown};
    }

    QVector<UsbDeviceType> types;
    QSet<UsbDeviceType> uniqueTypes;

    for (const QString &subDevName : subDevNames) {
        QString subDevPath = mainDir.filePath(subDevName);

        QString ifClass, ifName, ifSubclass, ifProto;
        UpmCommonFile::read(subDevPath, "/bInterfaceClass", ifClass);
        UpmCommonFile::read(subDevPath, "/interface", ifName);
        UpmCommonFile::read(subDevPath, "/bInterfaceSubClass", ifSubclass);
        UpmCommonFile::read(subDevPath, "/bInterfaceProtocol", ifProto);

        QString ifClassFmt = ifClass.trimmed().rightJustified(2, '0', true);
        ifName = ifName.trimmed();
        ifSubclass = ifSubclass.trimmed();
        ifProto = ifProto.trimmed();

        UsbDeviceType type = UsbDeviceType::Unknown;

        // 根据 USB_CLASS_MAP 进行设备类型识别
        if (ifClassFmt == "00") {
            type = UsbDeviceType::Unspecified;
        } else if (ifClassFmt == "01") {
            type = UsbDeviceType::Audio;
        } else if (ifClassFmt == "02") {
            type = UsbDeviceType::Communications;
        } else if (ifClassFmt == "03") {
            type = UsbDeviceType::HID;
        } else if (ifClassFmt == "05") {
            type = UsbDeviceType::Physical;
        } else if (ifClassFmt == "06") {
            // 图像设备，进一步区分 MTP 和 PTP
            if (ifSubclass == "01" && ifProto == "01") {
                type = UsbDeviceType::Ptp;
            } else if (ifName.contains("MTP", Qt::CaseInsensitive)) {
                type = UsbDeviceType::Mtp;
            } else {
                type = UsbDeviceType::Image;
            }
        } else if (ifClassFmt == "07") {
            type = UsbDeviceType::Printer;
        } else if (ifClassFmt == "08") {
            type = UsbDeviceType::MassStorage;
        } else if (ifClassFmt == "09") {
            type = UsbDeviceType::Hub;
        } else if (ifClassFmt == "0a") {
            type = UsbDeviceType::CDCData;
        } else if (ifClassFmt == "0b") {
            type = UsbDeviceType::SmartCard;
        } else if (ifClassFmt == "0c") {
            type = UsbDeviceType::ContentSecurity;
        } else if (ifClassFmt == "0e") {
            type = UsbDeviceType::Video;
        } else if (ifClassFmt == "0f") {
            type = UsbDeviceType::Healthcare;
        } else if (ifClassFmt == "10") {
            type = UsbDeviceType::AudioVideo;
        } else if (ifClassFmt == "11") {
            type = UsbDeviceType::Billboard;
        } else if (ifClassFmt == "dc") {
            type = UsbDeviceType::Diagnostic;
        } else if (ifClassFmt == "e0") {
            type = UsbDeviceType::WirelessController;
        } else if (ifClassFmt == "ef") {
            type = UsbDeviceType::Miscellaneous;
        } else if (ifClassFmt == "fe") {
            type = UsbDeviceType::ApplicationSpecific;
        } else if (ifClassFmt == "ff") {
            // 厂商特定设备，进一步区分 ADB
            if (ifSubclass == "42" && ifProto == "01") {
                type = UsbDeviceType::Adb;
            } else {
                type = UsbDeviceType::VendorSpecific;
            }
        }

        if (!uniqueTypes.contains(type)) {
            types.append(type);
            uniqueTypes.insert(type);
        }
    }

    if (types.isEmpty()) {
        return {UsbDeviceType::Unknown};
    }

    return types;
}

QString UsbRpmDevice::getDeviceTypeSuffix(int deviceIndex) const
{
    if (deviceIndex < 0 || deviceIndex >= m_usbDevices.count()) {
        return "";
    }

    const QVector<UsbDeviceType>& types = m_usbDevices[deviceIndex].deviceTypes;
    if (types.isEmpty()) {
        return "";
    }

    QStringList suffixes;
    for (UsbDeviceType type : types) {
        switch (type) {
        case UsbDeviceType::Unspecified:
            if (!suffixes.contains("Unspecified")) suffixes.append("Unspecified");
            break;
        case UsbDeviceType::Audio:
            if (!suffixes.contains("Audio")) suffixes.append("Audio");
            break;
        case UsbDeviceType::Communications:
            if (!suffixes.contains("Communications")) suffixes.append("Communications");
            break;
        case UsbDeviceType::HID:
            if (!suffixes.contains("HID")) suffixes.append("HID");
            break;
        case UsbDeviceType::Physical:
            if (!suffixes.contains("Physical")) suffixes.append("Physical");
            break;
        case UsbDeviceType::Image:
            if (!suffixes.contains("Image")) suffixes.append("Image");
            break;
        case UsbDeviceType::Mtp:
            if (!suffixes.contains("Mtp")) suffixes.append("Mtp");
            break;
        case UsbDeviceType::Ptp:
            if (!suffixes.contains("Ptp")) suffixes.append("Ptp");
            break;
        case UsbDeviceType::Printer:
            if (!suffixes.contains("Printer")) suffixes.append("Printer");
            break;
        case UsbDeviceType::MassStorage:
            if (!suffixes.contains("MassStorage")) suffixes.append("MassStorage");
            break;
        case UsbDeviceType::Hub:
            if (!suffixes.contains("Hub")) suffixes.append("Hub");
            break;
        case UsbDeviceType::CDCData:
            if (!suffixes.contains("CDCData")) suffixes.append("CDCData");
            break;
        case UsbDeviceType::SmartCard:
            if (!suffixes.contains("SmartCard")) suffixes.append("SmartCard");
            break;
        case UsbDeviceType::ContentSecurity:
            if (!suffixes.contains("ContentSecurity")) suffixes.append("ContentSecurity");
            break;
        case UsbDeviceType::Video:
            if (!suffixes.contains("Video")) suffixes.append("Video");
            break;
        case UsbDeviceType::Healthcare:
            if (!suffixes.contains("Healthcare")) suffixes.append("Healthcare");
            break;
        case UsbDeviceType::AudioVideo:
            if (!suffixes.contains("AudioVideo")) suffixes.append("AudioVideo");
            break;
        case UsbDeviceType::Billboard:
            if (!suffixes.contains("Billboard")) suffixes.append("Billboard");
            break;
        case UsbDeviceType::Diagnostic:
            if (!suffixes.contains("Diagnostic")) suffixes.append("Diagnostic");
            break;
        case UsbDeviceType::WirelessController:
            if (!suffixes.contains("WirelessController")) suffixes.append("WirelessController");
            break;
        case UsbDeviceType::Miscellaneous:
            if (!suffixes.contains("Miscellaneous")) suffixes.append("Miscellaneous");
            break;
        case UsbDeviceType::ApplicationSpecific:
            if (!suffixes.contains("ApplicationSpecific")) suffixes.append("ApplicationSpecific");
            break;
        case UsbDeviceType::VendorSpecific:
            if (!suffixes.contains("VendorSpecific")) suffixes.append("VendorSpecific");
            break;
        case UsbDeviceType::Adb:
            if (!suffixes.contains("Adb")) suffixes.append("Adb");
            break;
        case UsbDeviceType::Unknown:
            break;
        }
    }

    return suffixes.join(",");
}

QVector<UsbDeviceType> UsbRpmDevice::getDeviceTypes(int deviceIndex) const
{
    if (deviceIndex < 0 || deviceIndex >= m_usbDevices.count()) {
        return {};
    }
    return m_usbDevices[deviceIndex].deviceTypes;
}

bool UsbRpmDevice::setPowerStat(int deviceIndex, const QString &stat)
{
    if (stat == "auto" || stat == "on" || stat == "default") {
        if (deviceIndex < m_usbDevices.count()) {
            return m_usbDevices[deviceIndex].powerInfo->setDevicePowerStat(stat);
        }
    }
    return false;
}
bool UsbRpmDevice::setAllDevicePowerStat(const QString &stat)
{
    qDebug() << "usbdevice: Setting all device to power stat:" << stat;
    if (stat == "auto" || stat == "on" || stat == "default") {
        for (const auto &device : m_usbDevices) {
            device.powerInfo->setDevicePowerStat(stat);
        }
        return true;
    }
    return false;
}

bool UsbRpmDevice::matchInterfaceRule(const QString &ifClass, const QString &ifName,
                                       const QString &ifSubclass, const QString &ifProto,
                                       const QString &rulePattern)
{
    const int RULE_PARTS_COUNT = 4;
    QStringList ruleParts = rulePattern.split(":");

    if (ruleParts.size() < RULE_PARTS_COUNT) {
        return false;
    }

    QString ruleClass = ruleParts[0].trimmed();
    QString ruleName = ruleParts[1].trimmed();
    QString ruleSubclass = ruleParts[2].trimmed();
    QString ruleProto = ruleParts[3].trimmed();

    bool classMatch = ruleClass.isEmpty() || ifClass.contains(ruleClass, Qt::CaseInsensitive);
    bool nameMatch = ruleName.isEmpty() || ifName.contains(ruleName, Qt::CaseInsensitive);
    bool subclassMatch = ruleSubclass.isEmpty() || ifSubclass.contains(ruleSubclass, Qt::CaseInsensitive);
    bool protoMatch = ruleProto.isEmpty() || ifProto.contains(ruleProto, Qt::CaseInsensitive);

    return classMatch && nameMatch && subclassMatch && protoMatch;
}

bool UsbRpmDevice::shouldFilterDeviceByIgnore(int deviceIndex)
{
    QMap<QString, QString> hardwareControlConfig = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_HARDWARE_CONTROL);
    bool devIgnoreEnabled = hardwareControlConfig.contains(IGNORE_USB_DEV) &&
                            hardwareControlConfig.value(IGNORE_USB_DEV).toInt() == 1;

    if (devIgnoreEnabled && !m_devIgnoreListMap.isEmpty()) {
        QString devPath = m_usbDevices[deviceIndex].powerInfo->getDevicePath();

        QString vid, pid;
        UpmCommonFile::read(devPath, "/idVendor", vid);
        UpmCommonFile::read(devPath, "/idProduct", pid);

        vid = vid.trimmed();
        pid = pid.trimmed();

        QString currentVidPid;
        if (!vid.isEmpty() && !pid.isEmpty()) {
            currentVidPid = QString("%1:%2").arg(vid).arg(pid);
        }

        if (!currentVidPid.isEmpty()) {
            for (auto it = m_devIgnoreListMap.begin(); it != m_devIgnoreListMap.end(); ++it) {
                QString ignoreVidPid = it.value().trimmed();
                if (!ignoreVidPid.isEmpty() && currentVidPid.compare(ignoreVidPid, Qt::CaseInsensitive) == 0) {
                    qDebug() << "USB device filtered by VID:PID - Device:" << it.key()
                             << "VID:PID:" << currentVidPid << getDeviceName(deviceIndex);
                    return true;
                }
            }
        }
    }

    return false;
}

bool UsbRpmDevice::shouldFilterDeviceByType(int deviceIndex, const QString &usbType)
{
    if (deviceIndex < 0 || deviceIndex >= m_usbDevices.count()) {
        return false;
    }

    QMap<QString, QString> hardwareControlConfig = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_HARDWARE_CONTROL);

    // 步骤1：检查全局配置中是否启用了基于类别的过滤
    if (!hardwareControlConfig.contains(FILTER_USB_CLASS) ||
        hardwareControlConfig.value(FILTER_USB_CLASS).toInt() != 1) {
        qDebug() << "USB class-based filter not enabled, no filtering for type:" << usbType;
        return false;
    }

    // 步骤2：构建过滤配置的 key 名称，例如 usbRPMFilterAudio、usbRPMFilterHID
    QString filterKey = QString("usbRPMFilter%1").arg(usbType);

    // 步骤3：优先检查定制配置（extendConfig）中是否有该key的配置
    QString extendValueStr;
    bool hasExtendConfig = UpmCustomHardwareConfig::self()->getExtendConfig(filterKey, extendValueStr);

    if (hasExtendConfig) {
        if (extendValueStr.isEmpty()) {
            // 定制配置中设置为空字符串，表示禁用对该类型的过滤
            qDebug() << "USB device type filtering disabled by extend config for type:" << usbType;
            return false;
        } else {
            // 定制配置中有具体值，使用该值进行过滤匹配
            qDebug() << "USB device type filtered by extend config - Type:" << usbType
                     << "Rule:" << extendValueStr;

            // 获取设备的接口信息进行匹配
            return matchDeviceWithRule(deviceIndex, extendValueStr);
        }
    }

    // 步骤4：如果定制配置中没有，则检查全局配置中的过滤规则
    if (m_devFilterRulesMap.contains(filterKey)) {
        QString globalValueStr = m_devFilterRulesMap.value(filterKey);
        if (!globalValueStr.isEmpty()) {
            // 全局配置中有过滤规则，进行匹配
            qDebug() << "USB device type filtered by global config - Type:" << usbType
                     << "Rule:" << globalValueStr;
            return matchDeviceWithRule(deviceIndex, globalValueStr);
        }
    }

    // 步骤5：没有找到任何过滤规则，不过滤
    //qDebug() << "No filter rule found for USB device type:" << usbType << ", no filtering";
    return false;
}

bool UsbRpmDevice::matchDeviceWithRule(int deviceIndex, const QString &rulePattern)
{
    if (deviceIndex < 0 || deviceIndex >= m_usbDevices.count()) {
        return false;
    }

    const UsbDeviceInfo &deviceInfo = m_usbDevices[deviceIndex];
    QString devPath = deviceInfo.powerInfo->getDevicePath();

    // 遍历设备的所有接口，检查是否有接口匹配过滤规则
    QDir mainDir(devPath);
    if (!mainDir.exists()) {
        return false;
    }

    QStringList filters;
    filters << "*:*";
    mainDir.setNameFilters(filters);
    mainDir.setFilter(QDir::Dirs | QDir::NoDotAndDotDot);
    QStringList subDevNames = mainDir.entryList();

    for (const QString &subDevName : subDevNames) {
        QString subDevPath = mainDir.filePath(subDevName);

        QString ifClass, ifName, ifSubclass, ifProto;
        UpmCommonFile::read(subDevPath, "/bInterfaceClass", ifClass);
        UpmCommonFile::read(subDevPath, "/interface", ifName);
        UpmCommonFile::read(subDevPath, "/bInterfaceSubClass", ifSubclass);
        UpmCommonFile::read(subDevPath, "/bInterfaceProtocol", ifProto);

        // 如果任一接口匹配规则，则该设备应该被过滤
        if (matchInterfaceRule(ifClass.trimmed(), ifName.trimmed(),
                               ifSubclass.trimmed(), ifProto.trimmed(), rulePattern)) {
            qDebug() << "Device at" << devPath << "matches filter rule:" << rulePattern;
            return true;
        }
    }

    qDebug() << "Device at" << devPath << "does NOT match filter rule:" << rulePattern;
    return false;
}
