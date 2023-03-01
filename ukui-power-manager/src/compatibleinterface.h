#ifndef COMPATIBLEINTERFACE_H
#define COMPATIBLEINTERFACE_H

#include <QObject>
#include <QGSettings>
#include <QtDBus>
#include <QSettings>

#define BRIGHTNESS_SCHEMA  "org.ukui.power-manager"

class CompatibleInterface : public QObject
{
    Q_OBJECT
public:
    explicit CompatibleInterface(QObject *parent = nullptr);
    ~CompatibleInterface();

private:
    QGSettings *brightnesssettings;

    int brightnes;
    QDBusInterface *iface;
    QDBusInterface *interface;

signals:

};

#endif // COMPATIBLEINTERFACE_H
