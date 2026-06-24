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

#ifndef USBDEVICE_H
#define USBDEVICE_H

#include "devrpminterface.h"
#include "../upmcommonfile.h"

#define USB_DEVICE_PATH "/sys/bus/usb/devices/"

enum class UsbDeviceType {
    Unknown,            // 未知/未识别设备
    Unspecified,        // 00 - 未指定/厂商特定
    Audio,              // 01 - 音频设备
    Communications,     // 02 - 通信设备
    HID,                // 03 - 人机交互设备
    Physical,           // 05 - 物理设备
    Image,              // 06 - 图像设备
    Mtp,                // 06 - MTP 设备
    Ptp,                // 06 - PTP 设备
    Printer,            // 07 - 打印机
    MassStorage,        // 08 - 存储设备
    Hub,                // 09 - USB集线器
    CDCData,            // 0a - WWAN 数据设备
    SmartCard,          // 0b - 智能卡设备
    ContentSecurity,    // 0c - 安全设备
    Video,              // 0e - 视频设备
    Healthcare,         // 0f - 医疗设备
    AudioVideo,         // 10 - 音视频复合设备
    Billboard,          // 11 - Billboard设备
    Diagnostic,         // dc - 诊断设备
    WirelessController, // e0 - 无线控制器
    Miscellaneous,      // ef - 多功能设备
    ApplicationSpecific,// fe - 应用专用设备
    VendorSpecific,     // ff - 厂商自定义设备
    Adb,                // ff - ADB 设备
};

inline uint qHash(UsbDeviceType key, uint seed = 0) Q_DECL_NOTHROW
{
    return qHash(static_cast<int>(key), seed);
}

static const QMap<QString, QString> USB_CLASS_MAP = {
    {"00", "Unspecified"},
    {"01", "Audio"},          // 音频设备
    {"02", "Communications"}, // 通信设备
    {"03", "HID"},            // 人机交互设备
    {"05", "Physical"},       // 物理设备
    {"06", "Image"},          // 图像设备（Mtp/Ptp 同 06 类，由接口信息区分）
    {"07", "Printer"},        // 打印机
    {"08", "MassStorage"},    // 存储设备
    {"09", "Hub"},            // USB集线器
    {"0a", "CDCData"},        // WWAN 数据设备
    {"0b", "SmartCard"},      // 智能卡设备
    {"0c", "ContentSecurity"},// 安全设备
    {"0e", "Video"},          // 视频设备
    {"0f", "Healthcare"},     // 医疗设备
    {"10", "AudioVideo"},     // 音视频复合设备
    {"11", "Billboard"},      // Billboard设备
    {"dc", "Diagnostic"},     // 诊断设备
    {"e0", "WirelessController"}, // 无线控制器
    {"ef", "Miscellaneous"},  // 多功能设备
    {"fe", "ApplicationSpecific"}, // 应用专用设备
    {"ff", "VendorSpecific"}, // 厂商自定义设备（Adb 同 ff 类，由接口信息区分）
};

class UsbRpmDevice : public QObject, public DevRpmInterface
{
    Q_OBJECT
public:
    explicit UsbRpmDevice(QObject *parent = nullptr);

private:
    struct UsbDeviceInfo {
        DevicePowerInfo *powerInfo;
        QVector<UsbDeviceType> deviceTypes;

        UsbDeviceInfo() : powerInfo(nullptr) {}
        UsbDeviceInfo(DevicePowerInfo *info, const QVector<UsbDeviceType> &types)
            : powerInfo(info), deviceTypes(types) {}
    };

    QVector<UsbDeviceInfo> m_usbDevices;
    QString m_controlFile;

    void getDevicePowerInfo();
    bool deviceHasRuntimePM(const QString &devPath);
    QString getUsbDeviceName(const QString &devPath);
    QVector<UsbDeviceType> detectUsbDeviceTypes(const QString &devicePath);
    bool matchInterfaceRule(const QString &ifClass, const QString &ifName,
                                       const QString &ifSubclass, const QString &ifProto,
                                       const QString &rulePattern);

public:
    int getDeviceNum() const;
    bool setPowerStat(int deviceIndex, const QString &stat);
    bool setAllDevicePowerStat(const QString &stat);
    QString getDeviceTypeSuffix(int deviceIndex) const;
    QVector<UsbDeviceType> getDeviceTypes(int deviceIndex) const;

    // 判断指定设备索引是否应该被过滤
    bool shouldFilterDeviceByType(int deviceIndex, const QString &usbType);
    bool shouldFilterDeviceByIgnore(int deviceIndex);

private:
    bool matchDeviceWithRule(int deviceIndex, const QString &rulePattern);
};

#endif // USBDEVICE_H