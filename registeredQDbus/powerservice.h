#ifndef POWERSERVICE_H
#define POWERSERVICE_H

#include <QObject>
#include <ukui-service-interface/serviceinterface.h>

class PowerService : public QObject, public UKUI::ServiceInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID UKUIServicePluginInterface_iid FILE "metadata.json")
    Q_INTERFACES(UKUI::ServiceInterface)
public:
    explicit PowerService(QObject *parent = nullptr);
    QList<UKUI::ServiceObject *> getServiceObjects();
};

#endif // POWERSERVICE_H
