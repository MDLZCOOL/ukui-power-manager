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

#include "devpowercontrol.h"
#include "upmcustomhardwareconfig.h"
#include <QDebug>

DevPowerControl::DevPowerControl(QObject *parent) : QObject(parent)
{
    InitRpmDeviceMap();
}

DevPowerControl::~DevPowerControl() {}

void DevPowerControl::setAllDevicePerformance()
{
    setAllDevice("on");
}

void DevPowerControl::setAllDeviceBalance()
{
    setAllDevice("default");
}

void DevPowerControl::setAllDeviceSave()
{
    setAllDevice("auto");
}

//不在调用 转到SetDevicePowerCtl这个接口
void DevPowerControl::setAllDevice(QString mode)
{
    // if (m_pci != nullptr) {
    //     m_pci->setAllDevicePowerStat(mode);
    // }

    // if (m_i2c != nullptr) {
    //     m_i2c->setAllDevicePowerStat(mode);
    // }

    // if (m_sata != nullptr) {
    //     if (mode == "on") {
    //         m_sata->setAllDevicePowerStat("max_performance");
    //     } else if (mode == "auto") {
    //         m_sata->setAllDevicePowerStat("min_power");
    //     } else {
    //         m_sata->setAllDevicePowerStat(mode);
    //     }
    // }
}

void DevPowerControl::SetDevicePowerCtl(int mode, QString scene)
{
    m_powerPolicy = mode;
    QString value = nullptr;

    auto applyStandardRpmGroup = [&](const QString &group, DevRpmInterface *device) {
        QMap<QString, QString> powerConfig = device->getPowerConfig();
        value = UpmCustomHardwareConfig::self()->getScenekeyValue(mode, scene, group, powerConfig);
        device->setAllDevicePowerStat(value);
    };

    for (const auto &devRpmItem : m_rpmDeviceMap) {
        QString group = devRpmItem.first;
        auto &device = devRpmItem.second;

        // devfreq 固定为 policy 先于 max，在循环结束后按序应用
        if (group == UPM_GROUP_DEVFREQPOLICY || group == UPM_GROUP_DEVFREQMAX) {
            continue;
        }

        if (group == UPM_GROUP_USBRPM) {
            auto *usbDevice = dynamic_cast<UsbRpmDevice *>(device.get());
            if (usbDevice) {
                QMap<QString, QString> usbConfigMap = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_USBRPM);

                for (int i = 0; i < usbDevice->getDeviceNum(); ++i) {
                    if (usbDevice->shouldFilterDeviceByIgnore(i)) {
                        qDebug() << "USB device ignored, skipping:" << usbDevice->getDeviceName(i);
                        continue;
                    }

                    QString typeSuffix = usbDevice->getDeviceTypeSuffix(i);
                    if (!typeSuffix.isEmpty()) {
                        QStringList typeList = typeSuffix.split(",");

                        // 查找具有最高优先级的类型（包括配置值为"default"的情况）
                        QString bestMatchType;
                        int highestPriority = -1;
                        QString bestMatchValue;
                        bool deviceFullyFiltered = true;

                        for (const QString &type : typeList) {
                            // 首先检查该类型是否应该被过滤（基于实际设备接口信息匹配）
                            if (usbDevice->shouldFilterDeviceByType(i, type)) {
                                qInfo() << "USB device type filtered, skipping:" << type;
                                continue;
                            }

                            deviceFullyFiltered = false;

                            QString testValue = UpmCustomHardwareConfig::self()->getScenekeyValueWithSubClass(mode, scene,
                                                                            "UsbRPM", type, usbConfigMap);

                            // 从配置文件获取该类型的优先级
                            int currentPriority = UpmCustomHardwareConfig::self()->getUsbTypePriority(type);

                            // 如果当前类型的优先级高于已找到的最佳匹配，则更新
                            if (currentPriority > highestPriority) {
                                highestPriority = currentPriority;
                                bestMatchType = type;
                                bestMatchValue = testValue;
                            }
                        }

                        // 应用最高优先级匹配类型的电源设置
                        if (!bestMatchType.isEmpty()) {
                            qDebug() << "UsbRPM index:" << i << "bestMatchType" << bestMatchType
                                     << "priority:" << highestPriority << ", mode:"<< mode << "scene:" << scene
                                     << ", configValue: " << bestMatchValue;
                            usbDevice->setPowerStat(i, bestMatchValue);
                        } else if (deviceFullyFiltered) {
                            qDebug() << "USB device fully filtered by class, skipping:" << usbDevice->getDeviceName(i);
                            continue;
                        } else {
                            // 无类型专属配置时，使用通用的 USB RPM 配置
                            value = UpmCustomHardwareConfig::self()->getScenekeyValue(mode, scene, group, usbConfigMap);
                            qDebug() << "UsbRPM index (fallback): " << i <<", mode:"<< mode << "scene:" << scene << ", configValue: " << value;
                            usbDevice->setPowerStat(i, value);
                        }
                    } else {
                        value = UpmCustomHardwareConfig::self()->getScenekeyValue(mode, scene, group, usbConfigMap);
                        qDebug() << "UsbRPM index: " << i <<", mode:"<< mode << "scene:" << scene << ", configValue: " << value;
                        usbDevice->setPowerStat(i, value);
                    }
                }
            }
        } else {
            applyStandardRpmGroup(group, device.get());
        }
    }

    // 先写 governor，再写 max_freq，避免切换 governor 时重置已设置的上限
    auto policyIt = m_rpmDeviceMap.find(UPM_GROUP_DEVFREQPOLICY);
    if (policyIt != m_rpmDeviceMap.end()) {
        applyStandardRpmGroup(UPM_GROUP_DEVFREQPOLICY, policyIt->second.get());
    }
    auto maxIt = m_rpmDeviceMap.find(UPM_GROUP_DEVFREQMAX);
    if (maxIt != m_rpmDeviceMap.end()) {
        applyStandardRpmGroup(UPM_GROUP_DEVFREQMAX, maxIt->second.get());
    }
}

void DevPowerControl::InitRpmDeviceMap()
{
    QMap<QString, QString> hardwareControlConfig = UpmCustomHardwareConfig::self()->getConfig(UPM_GROUP_HARDWARE_CONTROL);
    
    qInfo() << "DevPowerControl::InitRpmDeviceMap: hardware control config loaded";
    for (auto it = hardwareControlConfig.begin(); it != hardwareControlConfig.end(); ++it) {
        qInfo() << "  " << it.key() << "=" << it.value();
    }

    if (hardwareControlConfig.value(UPM_GROUP_DEVFREQPOLICY).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_DEVFREQPOLICY] = std::unique_ptr<DevRpmInterface>(new DevFreqPolicyRpm(this));
        qDebug() << "DevPowerControl: DevFreqPolicyRpm initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_DEVFREQMAX).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_DEVFREQMAX] = std::unique_ptr<DevRpmInterface>(new DevFreqMaxRpm(this));
        qDebug() << "DevPowerControl: DevFreqMaxRpm initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_USBRPM).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_USBRPM] = std::unique_ptr<DevRpmInterface>(new UsbRpmDevice(this));
        qDebug() << "DevPowerControl: UsbRpmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_PCIRPM).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_PCIRPM] = std::unique_ptr<DevRpmInterface>(new PciRpmDevice(this));
        qDebug() << "DevPowerControl: PciRpmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_I2CRPM).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_I2CRPM] = std::unique_ptr<DevRpmInterface>(new I2cRpmDevice(this));
        qDebug() << "DevPowerControl: I2cRpmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_PCIEASPM).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_PCIEASPM] = std::unique_ptr<DevRpmInterface>(new PcieAspmDevice(this));
        qDebug() << "DevPowerControl: PcieAspmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_SATALINKPOWER).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_SATALINKPOWER] = std::unique_ptr<DevRpmInterface>(new SataLinkRpmDevice(this));
        qDebug() << "DevPowerControl: SataLinkRpmDevice initialized";
    }
    
    if (hardwareControlConfig.value(UPM_GROUP_SNAHDAINTELAUDIO).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_SNAHDAINTELAUDIO] = std::unique_ptr<DevRpmInterface>(new IntelAudioRpmDevice(this));
        qDebug() << "DevPowerControl: IntelAudioRpmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_NETWOl).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_NETWOl] = std::unique_ptr<DevRpmInterface>(new NetWolRpmDevice(this));
        qDebug() << "DevPowerControl: NetWolRpmDevice initialized";
    }
    
    if (hardwareControlConfig.value(UPM_GROUP_WAKEUPSOURCE).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_WAKEUPSOURCE] = std::unique_ptr<DevRpmInterface>(new WakeSourceRpmDevice(this));
        qDebug() << "DevPowerControl: WakeSourceRpmDevice initialized";
    }

    if (hardwareControlConfig.value(UPM_GROUP_KEYBOARDBACKLIGHT).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_KEYBOARDBACKLIGHT] = std::unique_ptr<DevRpmInterface>(new KeyboardBacklightDevice(this));
    }

    if (hardwareControlConfig.value(UPM_GROUP_CLUSTERMODE).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_CLUSTERMODE] = std::unique_ptr<DevRpmInterface>(new ClusterModeDevice(this));
    }


    if (hardwareControlConfig.value(UPM_GROUP_TOUCHSCREEN).toInt() == 1) {
        m_rpmDeviceMap[UPM_GROUP_TOUCHSCREEN] = std::unique_ptr<DevRpmInterface>(new TouchScreenDevice(this));
    }

    qDebug() << "DevPowerControl::InitRpmDeviceMap: total devices initialized:" << m_rpmDeviceMap.size();
}

