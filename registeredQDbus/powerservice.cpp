#include "powerservice.h" 
#include "sysdbusregister.h"
#include <ukui-service-interface/serviceobject.h>

PowerService::PowerService(QObject *parent) 
    : UKUI::ServiceInterface(), QObject{parent}
{
}

QList<UKUI::ServiceObject *> PowerService::getServiceObjects()
{
    auto instance = new SysdbusRegister;
    QList<UKUI::ServiceObject *> services;
    
    services << instance;
    return services;
}
