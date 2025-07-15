/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 *
 * Copyright (C) 2019 Tianjin KYLIN Information Technology Co., Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */
#ifndef POWER_H
#define POWER_H

#include <QObject>
#include <QtPlugin>
#include <QStyledItemDelegate>
#include <QGSettings>
#include <QDBusInterface>
#include <QDBusReply>
#include <QRadioButton>
#include <QButtonGroup>

#include <kysdk/applications/klabel.h>

#include "interface.h"
#include "comboxframe.h"
#include "lightlabel.h"
#include <kysdk/kysdk-system/libkysysinfo.h>
#include "kswitchbutton.h"
using namespace kdk;

namespace Ui {
class Power;
}

class Power : public QObject, CommonInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.ukcc.CommonInterface")
    Q_INTERFACES(CommonInterface)

public:
    explicit Power();
    ~Power();

public:
    QString plugini18nName()   Q_DECL_OVERRIDE;
    int pluginTypes()       Q_DECL_OVERRIDE;
    QWidget *pluginUi()   Q_DECL_OVERRIDE;
    const QString name() const Q_DECL_OVERRIDE;
    bool isShowOnHomePage() const Q_DECL_OVERRIDE;
    QIcon icon() const Q_DECL_OVERRIDE;
    bool isEnable() const Q_DECL_OVERRIDE;
    QString translationPath() const Q_DECL_OVERRIDE;

public:
    void initUI(QWidget *widget);
    void initInterface();
    void retranslateUi();
    void resetui();
    void setupComponent();
    void setupConnect();
    void initCustomPlanStatus();
    void isLidPresent();
    bool isHibernateSupply();
    bool isSuspendSupply();
    bool isExitBattery();
    bool QLabelSetText(QLabel *label, QString string);
    void clearAutoItem(QVBoxLayout *mLyt);
    void setFrame_Noframe(QFrame *frame);
    QFrame *setLine(QFrame *frame);
    void setHintLable();

    void hideComponent();
    void hideComponentByConf2();

private:

    QWidget *pluginWidget;

    QGSettings *settings;
    QGSettings *sessionSetting;
    QGSettings *stylesettings;
    QGSettings *sessionsettings;
    QGSettings *screensettings;
    QGSettings *m_centerSettings;
    QGSettings *m_qsettings;
    QGSettings *mProcManagerSettings = nullptr;
    QDBusInterface *hostLightStripDbus = nullptr;
    bool isSupportHostLight = false;

    QString pluginName;
    int pluginType;

    KLabel *m_customTitleLabel = nullptr;
    KLabel *m_powerPlanTitleLabel = nullptr;
    KLabel *m_batteryPlanTitleLabel = nullptr;
    KLabel *m_acBlankSleepTitleLabel = nullptr;
    KLabel *m_batteryBlankSleepTitleLabel = nullptr;
    QLabel *mSleepPwdLabel;
    QLabel *mWakenPwdLabel;
    QLabel *mPowerKeyLabel;
    QLabel *mCloseLabel = nullptr;
    QLabel *mCloseLabel_battery = nullptr;
    QLabel *mCloseHintIcon;
    QLabel *mCloseHintIcon_battery;
    LightLabel *mCloseHintLabel;
    LightLabel *mCloseHintLabel_battery;
    QLabel *mSleepLabel = nullptr;
    QLabel *mSleepLabel_battery = nullptr;
    QLabel *mCloseLidLabel;
    QLabel *mHostLightLabel;
    QLabel *mResourceLabel;
    QLabel *m_remainingTimeLabel = nullptr;
    QLabel *mPowerLabel;
    QLabel *mBatteryLabel;
    QLabel *mDarkenLabel;
    QLabel *mLowpowerLabel1;
    QLabel *mLowpowerLabel2;
    QLabel *mNoticeLabel;
    QLabel *mLowSaveLabel;
    QLabel *mBatterySaveLabel;
    QLabel *mDisplayTimeLabel;

    LightLabel *m_resourceDetailLabel = nullptr;

    QFrame *Powerwidget;
    QFrame *BlankSleepwidget;
    QFrame *PowerPlanwidget;
    QFrame *Batterywidget;
    QFrame *mSleepPwdFrame;
    QFrame *mWakenPwdFrame;
    QFrame *mPowerKeyFrame;
    QFrame *mCloseFrame;
    QFrame *mCloseFrame_battery = nullptr;
    QFrame *mSleepFrame;
    QFrame *mSleepFrame_battery = nullptr;
    QFrame *mCloseLidFrame;
    QFrame *mHostLightFrame;
    QFrame *mResourceFrame;
    QFrame *m_remainingTimeFrame = nullptr;
    QFrame *m_acBlankSleepFrame = nullptr;
    QFrame *m_batteryBlankSleepFrame = nullptr;
    QFrame *mBatteryPlanFrame;
    QFrame *mPowerFrame;
    QFrame *mBatteryFrame;
    QFrame *mDarkenFrame;
    QFrame *mLowpowerFrame;
    QFrame *mNoticeLFrame;
    QFrame *mLowSaveFrame;
    QFrame *mBatterySaveFrame;
    QFrame *mDisplayTimeFrame;

    QFrame* createSettingFrame(QWidget *parent, QLabel*& label, QComboBox*& comboBox, 
                            const QString& comboObjectName, 
                            bool showHint, const QString& hintText, QFrame*& line,
                            QLabel*& hintIcon, LightLabel*& hintLabel);

    QFrame* createSleepSectionWidget(QWidget *parent, QFrame *sectionWidget, QVBoxLayout *sectionLayout,
                                            KLabel *sectionTitleLabel, const QString &title,
                                            QFrame *&closeFrame, QFrame *&sleepFrame,
                                            QLabel *&closeLabel, QComboBox *&closeComboBox, QFrame *&closeLine,
                                            QLabel *&sleepLabel, QComboBox *&sleepComboBox, QFrame *&sleepLine,
                                            QLabel *&closeHintIcon, LightLabel *&closeHintLabel);

    QFrame *line_1;
    QFrame *line_2;
    QFrame *line_3;
    QFrame *line_4;
    QFrame *line_5;
    QFrame *line_6;
    QFrame *line_7;
    QFrame *line_8;
    QFrame *line_9;
    QFrame *line_10;
    QFrame *line_11;
    QFrame *line_12;
    QFrame *line_13;
    QFrame *line_14;

    QSpacerItem *mItem;

    QComboBox *mPowerKeyComboBox;
    QComboBox *mCloseComboBox;
    QComboBox *mCloseComboBox_battery = nullptr;
    QComboBox *mSleepComboBox;
    QComboBox *mSleepComboBox_battery = nullptr;
    QComboBox *mCloseLidComboBox;
    QComboBox *mPowerComboBox;
    QComboBox *mBatteryComboBox;
    QComboBox *mDarkenComboBox;
    QComboBox *m_lowpowerComboBox1;
    QComboBox *mLowpowerComboBox2;
    QComboBox *mNoticeComboBox;

    KSwitchButton *mSleepPwdBtn;
    KSwitchButton *mResourceSButton;
    KSwitchButton *m_remainingTimeSwitch = nullptr;
    KSwitchButton *mWakenPwdBtn;
    KSwitchButton *mHostLightSButton;
    KSwitchButton *mLowSaveBtn;
    KSwitchButton *mBatterySaveBtn;
    KSwitchButton *mDisplayTimeBtn;

    QButtonGroup *mPowerBtnGroup;

    QSpacerItem *verticalSpacer;
    QSpacerItem *verticalSpacer_1;
    QSpacerItem *verticalSpacer_2;

    QStringList buttonStringList;
    QStringList sleepStringList;
    QStringList sleepStringList_battery;
    QStringList closeStringList;
    QStringList closeStringList_battery;
    QStringList closeLidStringList;
    QStringList PowerplanStringList;
    QStringList BatteryplanStringList;
    QStringList DarkenStringList;
    QStringList LowpowerStringList;

    QStringList mKeys;

    QVBoxLayout *BatteryLayout;
    QVBoxLayout *PowerLayout;
    QVBoxLayout *m_acBlankSleepLayout = nullptr;
    QVBoxLayout *m_batteyBlankSleepLayout = nullptr;
    QVBoxLayout *mverticalLayout;

    QDBusInterface *mHibernateInterface = nullptr;

    bool mFirstLoad;
    bool mIsExistLid;
    bool m_isExistHibernate; // 休眠
    bool m_isExistSuspend;   // 睡眠
    bool mHasBat;
private slots:
    void setVisibleBySecurity();
    void setEnableBySecurity();

private:
    bool kconf2Enable(const QString &cloudPlatForm) const;
};

#endif // POWER_H
