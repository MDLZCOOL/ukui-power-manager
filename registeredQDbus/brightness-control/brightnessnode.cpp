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
#include <QMap>
#include <QFileInfo>
#include <QTextStream>
#include <QDebug>

#include "brightnessnode.h"
#include "hardware-reader/hardwarereader.h"
/*
 * 根据笔记本概率性无法设置亮度的问题，由于使用log5qt的机制，无法记录提权
 * 进程的日志，暂时无法分析，只能根据最大亮度为0，以及不支持设置亮度的情况。
 * 制定如下策略：
 * 1.先判断设备是否支持亮度。
 * 2.读取设备的亮度信息。
 * 3.如果支持亮度，但是亮度读取失败则重试若干次。
 */
BrightnessNode::BrightnessNode(QObject *parent) :
    m_maxbrightness(0),
    m_hasEffectiveNode(false),
    m_isBrightnessEnhancementSupported(false),
    QObject(parent)
{
    m_isCanAdjustBright = isSupportAdjustBrightness();

    if (true == m_isCanAdjustBright) {
        m_BrightnessTimer = new QTimer(this);
        m_BrightnessTimer->setSingleShot(false);
        QObject::connect(m_BrightnessTimer, &QTimer::timeout, this, &BrightnessNode::onBrightnessTimeOut);
        m_BrightnessTimer->start(1000);
    }
}

BrightnessNode::~BrightnessNode() {}

void BrightnessNode::initBrightnessNodeInfo(QString &brightnessNode)
{
    QDir brightnessNodeDir(BRIGHTNESS_NODE_PATH);

    static QMap<QString,QString> nodeTypeMap;


    if (!brightnessNode.isNull()) {
        m_effectiveNodePath = BRIGHTNESS_NODE_PATH + brightnessNode;
        m_hasEffectiveNode = true;
        m_maxbrightness = getBrightnessNodeFileContent(m_effectiveNodePath, "/max_brightness").toInt();

        if (0 < m_maxbrightness) {
            return;
        }
        qWarning() << "max brightness get error!";
    }



    m_nodeDirs.clear();
    m_nodeDirs = brightnessNodeDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    for (int i = 0; i < m_nodeDirs.size(); ++i) {
        nodeTypeMap.insert(getBrightnessNodeFileContent(BRIGHTNESS_NODE_PATH + m_nodeDirs.at(i), "/type"),
                        BRIGHTNESS_NODE_PATH + m_nodeDirs.at(i));
    }

    qWarning() << "all nodeDir" << nodeTypeMap;
    QStringList nodeTypes = {"firmware", "platform", "raw"};//优先级.
    for (int i = 0; i < nodeTypes.size(); ++i) {
        if (nodeTypeMap.keys().contains(nodeTypes[i])) {
            m_effectiveNodePath = nodeTypeMap[nodeTypes[i]];
            m_hasEffectiveNode = true;
            m_maxbrightness = getBrightnessNodeFileContent(m_effectiveNodePath, "/max_brightness").toInt();
            break;
        }
    }
}


bool BrightnessNode::isSupportAdjustBrightness()
{
    QFile file("/sys/class/dmi/id/chassis_type");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QString chassisType = file.readAll().trimmed();
        file.close();

        // Chassis types:
        // 3 - Desktop
        // 6 - Laptop 笔记本
        // 8 - Convertible - 可变(PC平板二合一)
        // 9 - Detachable
        // 10 - Tablet  - 平板
        // 31 - All-in-One - 一体机。 （一体机也存在亮度节点,也算支持亮度调节把）
        if (chassisType == "6" ||
                chassisType == "8" ||
                chassisType == "9" ||
                chassisType == "10" ||
                chassisType == "13") {
            return true; // Laptop, Convertible, Detachable, Tablet
        } else {
            return false; // Desktop or other
        }
    } else {
        return false; // Unable to read file
    }
}

QString BrightnessNode::getBrightnessNodeFileContent(const QString &strNodePath, const QString &strNodeFile)
{
    QFile nodeFile(strNodePath + strNodeFile);
    if (!nodeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "open file error :" << strNodePath + strNodeFile;
        return "";
    }

    QString fileContent = nodeFile.readLine();
    nodeFile.close();
    qWarning() << "read" << nodeFile.fileName() << fileContent;
    return fileContent.remove('\n');
}

bool BrightnessNode::canSetBrightness()
{
    return m_hasEffectiveNode;
}

int BrightnessNode::getMaxBrightness()
{
    return m_maxbrightness;
}

int BrightnessNode::getCurrentBrightness()
{
    return getBrightnessNodeFileContent(m_effectiveNodePath, "/brightness").toInt();
}

QString BrightnessNode::setCurrentBrightness(int iBrightness)
{
    if (false == m_hasEffectiveNode) {
        return "no effective node";
    }

    QFile brightnessFile(m_effectiveNodePath + "/brightness");
    if (!brightnessFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return "false";
    }

    QTextStream in(&brightnessFile);
    in << iBrightness << endl;
    brightnessFile.close();

    return QString("%1 set brightness %2").arg(m_effectiveNodePath).arg(iBrightness);
}

void BrightnessNode::onBrightnessTimeOut()
{
    static QString brightnessNode = UpmCustomHardwareConfig::self()->getBrightnessNode();
    static int getBrightnessNodeTimes = 0;

    initBrightnessNodeInfo(brightnessNode);
    qWarning() << "node path :" << m_effectiveNodePath;
    if (getBrightnessNodeTimes++ > 3 ||
            true == m_hasEffectiveNode ||
            m_maxbrightness > 0) {
        qWarning()<<"effectNode"<<m_hasEffectiveNode;
        qWarning()<<"maxBrightness"<<m_maxbrightness;
        m_BrightnessTimer->stop();
    }

    // BrightnessEnhancement‌ 判断是否支持亮度增强
    const QStringList bn_enhancementSupported  = {"LXKT-FTD3-X1", "LXKT-FTD3-N8"};
    const int BRIGHTNESS_ENHANCEMENT_NIT_400_NODE_VALUE   = 1637;//亮度值小于400nit对应的节点值时不支持亮度增强

    if (m_isCanAdjustBright
            && (m_maxbrightness >= BRIGHTNESS_ENHANCEMENT_NIT_400_NODE_VALUE)
            && bn_enhancementSupported.contains(HardwareReader::instance()->getDMIInfo("board_name"), Qt::CaseInsensitive)
            && EdidComparator::isSameScreen())
    {
        m_isBrightnessEnhancementSupported = true;
        qInfo() << "Support brightness enhancement, 400 nit value=" << BRIGHTNESS_ENHANCEMENT_NIT_400_NODE_VALUE << " maxBrightness=" << m_maxbrightness;
    }
}

bool BrightnessNode::isBrightnessEnhancementSupported()
{
    return m_isBrightnessEnhancementSupported;
}
