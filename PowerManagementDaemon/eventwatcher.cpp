/*
 * Copyright 2021 KylinSoft Co., Ltd.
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

#include "eventwatcher.h"

EventWatcher::EventWatcher()
{
    const QByteArray powerManagerSettingsId(POWER_MANAGER_SETTINGS);
    m_powerManagerGsettings = new QGSettings(powerManagerSettingsId);

    const QByteArray screenSaverSettingsId(SCREEN_SAVER_SETTINGS);
    m_screenSaverGsettings = new QGSettings(screenSaverSettingsId);

    m_globalConfig = new GlobalConfig();
    connect(m_globalConfig, SIGNAL(userActiveSignal(bool)), this, SLOT(userActiveSlot(bool)));
    m_pInitTimer = new QTimer(this);
    connect(m_pInitTimer, SIGNAL(timeout()), this, SLOT(onInitTimerOut()));
    
    m_isFlemingX = checkDeviceModel("isFlemingXModel");
    m_reserveBrightnessPercent = m_isFlemingX ? 0.0 : 0.1;
}

EventWatcher::~EventWatcher()
{
    delete m_powerManagerGsettings;
    delete m_screenSaverGsettings;
    delete m_globalConfig;
    delete m_pInitTimer;
}

void EventWatcher::initEventWatcher()
{
    m_pInitTimer->start(1200);
    double userBrightnessPercent = 0.0f;

    initBrightness();

    if (-1.0 == m_powerManagerGsettings->get(BRIGHTNESS_AC).toDouble()) {
        if (mDynamicBrightness > 0 && mUserBrightness > mReserveBrightness) {
            userBrightnessPercent = m_isFlemingX ? m_flx->convert2UiValue(mUserBrightness) : (mUserBrightness - mReserveBrightness) * 100 / mDynamicBrightness;
        }

        m_powerManagerGsettings->set(BRIGHTNESS_AC, userBrightnessPercent);
        qDebug() << "init user brightness ac is :" << userBrightnessPercent;
        getUserBrightness();
        setBrightness();
    }

    if (true == m_powerManagerGsettings->get(PERCENT_LOW_REDUCE_BRIGHTNESS).toBool()) {
        percentageLowRegulateBrightness(false);
    }

    connect(m_powerManagerGsettings, &QGSettings::changed, this, [=](const QString &key) {
        if (key == BRIGHTNESS_AC) {
            getUserBrightness();
            setBrightness();
            m_powerManagerGsettings->set(PERCENT_LOW_REDUCE_BRIGHTNESS, false);
        }
    });

    initAcpiSocket();
}

void EventWatcher::initAcpiSocket()
{
    m_socket = new QLocalSocket(this);
    connect(m_socket, &QLocalSocket::connected, this, [=]() { qDebug() << "acpi socket connected success"; });
    connect(m_socket, &QLocalSocket::readyRead, this, [=]() {
        QByteArray data = m_socket->readAll();
        QString str = QString(data).simplified();
        if (-1 != str.indexOf("thermal_zone LNXTHERM:00 000000f1 00000001", 0, Qt::CaseInsensitive)) {
            hibernate();
        }
    });

    m_socket->connectToServer("/var/run/acpid.socket");
    qDebug() << m_socket->state();
}

void EventWatcher::initBrightness()
{
    mMaxBrightness = controlPowerManagement(GET_MAX_BRIGHTNESS);
    qDebug() << "max brightness is :" << mMaxBrightness;

    mUserBrightness = controlPowerManagement(GET_BRIGHTNESS);
    qDebug() << "the current brightness value of the machine is :" << mUserBrightness;

    if (mMaxBrightness > 0) {
        mReserveBrightness = mMaxBrightness * m_reserveBrightnessPercent;
        mDynamicBrightness = mMaxBrightness - mReserveBrightness;
    } else {
        mReserveBrightness = 0;
        mDynamicBrightness = 0;
    }

    m_flx = new FlemingX(mMaxBrightness, this);
    qDebug() << "init reserve brightness is :" << mReserveBrightness;
}

void EventWatcher::getUserBrightness()
{
    double userBrightnessPercent = m_powerManagerGsettings->get(BRIGHTNESS_AC).toDouble();
    qDebug() << "user brightness percent is :" << userBrightnessPercent;

    if (userBrightnessPercent < 0) {
        return;
    }

    userBrightnessPercent = qMin(userBrightnessPercent , 100.0);//最大值为20，则20%应该对应4，10%对应3,25%:对应5，80%对应16。
                                                                //最大值为200，则20%应该对应40，10%对应30,25%:50，80%对应160。
                                                                //最大值为255，则20%应该对应50.5，10%对应37.75,25%:63.75，80%对应20。
    if(m_isFlemingX){
        mUserBrightness = m_flx->convert2NodeValue(userBrightnessPercent);
    } else {
        mUserBrightness = (userBrightnessPercent <= 20 ? (userBrightnessPercent * 0.5 + m_reserveBrightnessPercent * 100) : userBrightnessPercent)*mMaxBrightness/100;
    }                                                            
    qDebug() << "user brightness is :" << mUserBrightness;
}

void EventWatcher::setBrightness()
{
    controlPowerManagement(REGULATE_BRIGHTNESS, mUserBrightness);
}

void EventWatcher::setGsettings(QString key, QVariant value)
{
    m_powerManagerGsettings->set(key, value);
}

void EventWatcher::turnOffDisplay()
{
    //调用关闭显示器的接口
    if ("wayland" == qgetenv("XDG_SESSION_TYPE")) {
        system("export QT_QPA_PLATFORM=wayland && kscreen-doctor --dpms off &");
    } else {
        system("xset dpms force off &");
    }
    qDebug() << "The display is turned off" << qgetenv("XDG_SESSION_TYPE");
}

void EventWatcher::turnOnDisplay()
{
    if ("wayland" == qgetenv("XDG_SESSION_TYPE")) {
        system("export QT_QPA_PLATFORM=wayland && kscreen-doctor --dpms on &");
    } else {
        system("xset dpms force on &");
    }
    qDebug() << "The display is turned on" << qgetenv("XDG_SESSION_TYPE");
}

void EventWatcher::suspend()
{
    controlLogin1Manager(LOGIN1_DBUS_SET_SUSPEND);
}

void EventWatcher::hibernate()
{
    controlLogin1Manager(LOGIN1_DBUS_SET_HIBERNATE);
}

void EventWatcher::powerOff()
{
    controlLogin1Manager(LOGIN1_DBUS_SET_POWEROFF);
}

void EventWatcher::turnOffDisplaySignal()
{
    const bool state = true;
    QDBusMessage msg = QDBusMessage::createSignal("/", "ukui.power.manager", "TurnOffDisplay");
    msg << state;
    QDBusConnection::sessionBus().send(msg);
    qDebug() << "send turn off display msg";
}

void EventWatcher::percentageLowRegulateBrightness(bool percentageLowState)
{
    if (true == m_isFlemingX) {
        qDebug() << "flemingx机器，不支持低电量下降低亮度";
        return;
    }
    
    m_powerManagerGsettings->blockSignals(true);

    double userBrightnessPercent = m_powerManagerGsettings->get(BRIGHTNESS_AC).toDouble();
    if (true == percentageLowState) {
        userBrightnessPercent =  userBrightnessPercent > 10 ? userBrightnessPercent - 10 : 0;
    } else {
        if (true == m_powerManagerGsettings->get(PERCENT_LOW_REDUCE_BRIGHTNESS).toBool()) {
            userBrightnessPercent += 10;
        } else {
            m_powerManagerGsettings->blockSignals(false);
            return ;
        }
    }

    if (userBrightnessPercent > 0) {
        if (userBrightnessPercent < 100) {
            mUserBrightness = mReserveBrightness + userBrightnessPercent * mDynamicBrightness / 100;
        } else {
            mUserBrightness = mMaxBrightness;
        }
    } else {
        mUserBrightness = mReserveBrightness;
    }

    controlPowerManagement(REGULATE_BRIGHTNESS, mUserBrightness);

    m_powerManagerGsettings->set(BRIGHTNESS_AC, userBrightnessPercent);

    m_powerManagerGsettings->set(PERCENT_LOW_REDUCE_BRIGHTNESS, percentageLowState);

    QTimer::singleShot(10, this, [=]() {
        m_powerManagerGsettings->blockSignals(false);
    });
}

void EventWatcher::handleMiniBrightness()
{
    setBrightness();
}

void EventWatcher::controlLogin1Manager(QString action)
{
    QDBusInterface dbusInterface("org.freedesktop.login1",
                                 "/org/freedesktop/login1",
                                 "org.freedesktop.login1.Manager",
                                 QDBusConnection::systemBus());
    dbusInterface.call(action, false);
    qInfo() << "system will" << action;
}

bool EventWatcher::checkDeviceModel(const QString &methodName)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, 
        POWER_MANAGEMENT_PATH, 
        POWER_MANAGEMENT_INTERFACE_NAME, 
        QDBusConnection::systemBus());

    // 检查接口是否有效
    if (!iface.isValid()) {
        QString errorMsg = QDBusConnection::systemBus().lastError().message();
        qWarning() << "设备检测错误 - DBus接口无效:" << errorMsg;
        return false;
    }

    // 调用DBus方法
    QDBusReply<bool> reply = iface.call(methodName);
    
    // 检查回复是否有效
    if (!reply.isValid()) {
        qWarning() << "设备检测失败 - DBus调用错误:" << reply.error().name() 
                   << "-" << reply.error().message();
        return false;
    }
    
    return reply.value();
}

//此处代码后期可以进行优化
int EventWatcher::controlPowerManagement(const QString &type)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, POWER_MANAGEMENT_PATH, POWER_MANAGEMENT_INTERFACE_NAME, QDBusConnection::systemBus());
    QDBusReply<qulonglong> reply = iface.call(type);
    return reply.value();
}

void EventWatcher::controlPowerManagement(const QString &type, const qulonglong &brightness)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, POWER_MANAGEMENT_PATH, POWER_MANAGEMENT_INTERFACE_NAME, QDBusConnection::systemBus());
    iface.call(type, brightness);
}

void EventWatcher::controlPowerManagement(const QString &type, const int &value)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, POWER_MANAGEMENT_PATH, POWER_MANAGEMENT_INTERFACE_NAME, QDBusConnection::systemBus());
    iface.call(type, value);
}

void EventWatcher::controlPowerManagement(const QString &type, const bool &value)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, POWER_MANAGEMENT_PATH, POWER_MANAGEMENT_INTERFACE_NAME, QDBusConnection::systemBus());
    iface.call(type, value);
}

void EventWatcher::controlPowerManagement(const QString &type, const QString &contrl)
{
    QDBusInterface iface(
        POWER_MANAGEMENT_SERVICE, POWER_MANAGEMENT_PATH, POWER_MANAGEMENT_INTERFACE_NAME, QDBusConnection::systemBus());
    iface.call(type, contrl);
}


void  EventWatcher::userActiveSlot(bool isLogin)
{
    if(isLogin == true)
    {
        syncFromGlobalConfig();
        qDebug() <<"user login syncFromGlobalConfig";
    }
    else
    {
        syncToGlobalConfig();
        qDebug() <<"user logout SyncToGlobalConfig";
    }
}

void EventWatcher::onInitTimerOut()
{
    static int retry = 0;
    double userBrightnessPercent = 0.0f;
    initBrightness();

    if (0 == mMaxBrightness && retry++ < 3) {
       qDebug() << "mMaxBrightness get error!";
       return;
    }
    m_pInitTimer->stop();
    qDebug() << "mMaxBrightness:"<< mMaxBrightness << retry;
    m_globalConfig->initGlobalConfig();
    syncFromGlobalConfig();

    qDebug() << "init EventWatcher";

    if (-1.0 == m_powerManagerGsettings->get(BRIGHTNESS_AC).toDouble()) {
        if (mDynamicBrightness > 0 && mUserBrightness > mReserveBrightness) {
            userBrightnessPercent = (mUserBrightness - mReserveBrightness) * 100 / mDynamicBrightness;
        }
        if (mUserBrightness == 0.0) {
            userBrightnessPercent = DEFAULT_BRIGHTNESS_PERCENT; //默认亮度为70%
            qWarning() << "user brightness is 0, set default brightness percent:" << userBrightnessPercent;
        }
        m_powerManagerGsettings->set(BRIGHTNESS_AC, userBrightnessPercent);
        qDebug() << "init user brightness ac is :" << userBrightnessPercent;
        getUserBrightness();
        setBrightness();
        m_globalConfig->writeGlobalParam(BRIGHTNESS_AC, m_powerManagerGsettings->get(BRIGHTNESS_AC));
    }

    if (true == m_powerManagerGsettings->get(PERCENT_LOW_REDUCE_BRIGHTNESS).toBool()) {
        percentageLowRegulateBrightness(false);
    }

    connect(m_powerManagerGsettings, &QGSettings::changed, this, [=](const QString &key) {
        if (key == BRIGHTNESS_AC) {
            getUserBrightness();
            setBrightness();
            m_powerManagerGsettings->set(PERCENT_LOW_REDUCE_BRIGHTNESS, false);
        }

        m_globalConfig->writeGlobalParam(key, m_powerManagerGsettings->get(key));
    });

    connect(m_screenSaverGsettings, &QGSettings::changed, this, [=](const QString &key) {
        qDebug() << "write screen saver settings";
        if (key == SLEEPACTIVATIONENABLED || key == CLOSEACTIVATIONENABLED) {
            m_globalConfig->writeGlobalParam(key, m_screenSaverGsettings->get(key));
            qDebug() << "write screen saver settings";
        }
    });

    initAcpiSocket();
}

void EventWatcher::syncFromGlobalConfig()
{
    QVariantMap map;

    bool ret = m_globalConfig->readAllGlobalParam(map);
    if(ret == true){
        Q_FOREACH(const QString key, map.keys()) {
            qDebug()<<"syncFromGlobalConfig set:"<<key<<" value: "<<map[key];
            if (key == SLEEPACTIVATIONENABLED || key == CLOSEACTIVATIONENABLED) {
                m_screenSaverGsettings->set(key,map[key]);
            }
            else{
                m_powerManagerGsettings->set(key,map[key]);
            }
         }

    }
}
void EventWatcher::syncToGlobalConfig()
{
    QVariantMap map;
    Q_FOREACH(const QString key, m_powerManagerGsettings->keys()) {
        qDebug()<<"syncFromGlobalConfig set:"<<key<<" value: "<<m_powerManagerGsettings->get(key);
        m_powerManagerGsettings->set(key, m_powerManagerGsettings->get(key));
     }

    m_globalConfig->writeAllGlobalParam(map);
}
