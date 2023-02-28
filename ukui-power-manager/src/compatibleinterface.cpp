#include "compatibleinterface.h"
#include <QtDebug>

#define BRIGHTNESS           "brightnessAc"
#define GET_BRIGHTNESS       "GetBrightness"
#define BRIGHTNESS_VALUE     "brightness"
CompatibleInterface::CompatibleInterface(QObject *parent) : QObject(parent)
{
    const QByteArray brightSettings(BRIGHTNESS_SCHEMA);
    brightnesssettings = new QGSettings(brightSettings, QByteArray(), this);

    interface = new QDBusInterface("org.ukui.powermanagement",
                         "/",
                         "org.ukui.powermanagement.interface",
                         QDBusConnection::systemBus());

    connect(brightnesssettings, &QGSettings::changed, [=](QString key) {
        if (BRIGHTNESS == key) {
            brightnes=brightnesssettings->get(BRIGHTNESS).toInt();
            interface->call("RegulateBrightness",brightnes);
            qDebug()<<"brightness"<<brightnes;
        }
    });
}

CompatibleInterface::~CompatibleInterface()
{
    delete iface;
    delete interface;
}
