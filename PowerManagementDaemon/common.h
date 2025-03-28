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
#ifndef COMMON_H
#define COMMON_H

#include <QDebug>

#include "upm-control-dbus/upm_controldbus.h"
#include "upm-upower-dbus/upm_upowerdbus.h"
#include "upm-gsettings/upm_gsettings.h"
#include "upm-gsettings/upm_customdefaultgsettings.h"
#include "upm-common-dbus/upm_commondbus.h"

#include "upm_checkconfig.h"

enum class power_policy
{
    power_policy_performance = 0,
    power_policy_balance,
    power_policy_powersave,
    power_policy_unknown
};

#define REDUCE_BRIGHTNESS    0
#define INCREASE_BRIGHTNESS  1

#define UPM_POWER_CONFIG_ERROR        "error"
#define UPM_POWER_ACTION_NOTHING      "nothing"
#define UPM_POWER_ACTION_BLANK        "blank"
#define UPM_POWER_ACTION_SUSPEND      "suspend"
#define UPM_POWER_ACTION_HIBERNATE    "hibernate"
#define UPM_POWER_ACTION_SHUTDOWN     "shutdown"

#define DEFAULE_BRIGHTNESS_PERCNET      66
#define DEFAULE_PERCENTAGE_LOW          20
#define DEFAULE_PERCENTAGE_ACTION       5
#define DEFAULE_SLEEP_DISPLAY_TIME      600
#define DEFAULE_SLEEP_COMPUTER_TIME     900
#define DEFAULE_IDLE_BRIGHTNESS         70

//gsettings 配置
#define POWER_MANAGER_SETTINGS   "org.ukui.power-manager"
#define SLEEP_DISPLAY_AC_KEY     "sleepDisplayAc"
#define SLEEP_DISPLAY_BAT_KEY    "sleepDisplayBattery"   //空闲关闭显示器
#define SLEEP_COMPUTER_AC        "sleepComputerAc"
#define SLEEP_COMPUTER_BATTERY   "sleepComputerBattery"  //空闲随睡

#define IDLE_BRIGHTNESS          "idleBrightness"        //空闲状态亮度,降低到当前亮度的
#define IDLE_POWER_POLICY_AUTO   "idlePowerPolicyAuto"   //空闲时切换电源策略

#define BRIGHTNESS_AC            "brightnessAc"          //亮度值
#define BRIGHTNESS_BATTERY       "brightnessBattery"
#define BUTTON_LID_AC            "buttonLidAc"           //盒盖事件触发操作
#define BUTTON_LID_BATTERY       "buttonLidBattery"
#define POWER_POLICY_AC          "powerPolicyAc"         //电源策略(0:性能 1:平衡 2:节能)
#define POWER_POLICY_BATTERY     "powerPolicyBattery"
#define POWER_POLICY_CURRENT     "powerPolicyCurrent"
#define POWER_POLICY_BATTERY_BACKUP     "powerPolicyBatteryBackup"
#define POWER_POLICY_AUTO        "powerPolicyAuto"
#define ON_BATTERY_AUTO_SAVE     "onBatteryAutoSave"     //电池自动开启节能模式
#define LOW_BATTERY_ATUO_SAVE    "lowBatteryAutoSave"    //低电量时自动开启节能模式
#define PERCENTAGE_LOW           "percentageLow"         //低电量百分百通知
#define PERCENTAGE_ACTION        "percentageAction"      //极低电量
#define ACTION_CRITICAL_BATTERY  "actionCriticalBattery" //极低电量时执行

#define PERCENT_LOW_REDUCE_BRIGHTNESS  "percentageLowReduceBrightness"

#define PRE_POWER_MODE    "preprocessPowerMode"

//dbus 配置
#define GNOME_SESSION_MANAGER               "org.gnome.SessionManager.Presence"
#define SESSION_MANAGER_PATH                "/org/gnome/SessionManager/Presence"
#define POWER_MANAGEMENT_SERVICE            "org.ukui.powermanagement"
#define POWER_MANAGEMENT_PATH               "/"
#define POWER_MANAGEMENT_INTERFACE_NAME     "org.ukui.powermanagement.interface"
#define FREEDESKTOP_UPOWER                  "org.freedesktop.DBus.Properties"

#define UPOWER_PATH                         "/org/freedesktop/UPower"
#define UPOWER_SERVICE                      "org.freedesktop.UPower"
#define UPOWER_DISPLAY_PATH                 "/org/freedesktop/UPower/devices/DisplayDevice"

#endif // COMMON_H
