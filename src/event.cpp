/**
 * @file event.cpp
 * @brief Реализация шины событий.
 */
#include "grp/event.h"

#include <stdlib.h>

#include "grp/util.h"

GrpEventBus *grp_event_bus_create(void)
{
    return (GrpEventBus *)calloc(1U, sizeof(GrpEventBus));
}

void grp_event_bus_destroy(GrpEventBus *bus)
{
    size_t index;

    if (bus == NULL) {
        return;
    }
    for (index = 0U; index < bus->count; ++index) {
        GrpObserver *observer = bus->observers[index];
        if (observer != NULL && observer->ops != NULL && observer->ops->destroy != NULL) {
            observer->ops->destroy(observer);
        }
    }
    free(bus->observers);
    free(bus);
}

bool grp_event_bus_subscribe(GrpEventBus *bus, GrpObserver *observer)
{
    GrpObserver **resized;
    size_t new_capacity;

    if (bus == NULL || observer == NULL) {
        return false;
    }

    if (bus->count == bus->capacity) {
        new_capacity = bus->capacity == 0U ? 4U : bus->capacity * 2U;
        resized = (GrpObserver **)realloc(bus->observers, new_capacity * sizeof(*resized));
        if (resized == NULL) {
            return false;
        }
        bus->observers = resized;
        bus->capacity = new_capacity;
    }

    bus->observers[bus->count++] = observer;
    return true;
}

void grp_event_bus_publish(GrpEventBus *bus, const GrpEvent *event)
{
    size_t index;

    if (bus == NULL || event == NULL) {
        return;
    }
    for (index = 0U; index < bus->count; ++index) {
        GrpObserver *observer = bus->observers[index];
        if (observer != NULL && observer->ops != NULL && observer->ops->on_event != NULL) {
            observer->ops->on_event(observer, event);
        }
    }
}

size_t grp_event_bus_subscriber_count(const GrpEventBus *bus)
{
    return bus == NULL ? 0U : bus->count;
}

const char *grp_event_type_code(GrpEventType type)
{
    switch (type) {
    case GRP_EVENT_READING:
        return "READING";
    case GRP_EVENT_PARAM_CHANGE:
        return "PARAM_CHANGE";
    case GRP_EVENT_STATE_CHANGE:
        return "STATE_CHANGE";
    case GRP_EVENT_LINE_SWITCH:
        return "LINE_SWITCH";
    case GRP_EVENT_REGULATOR_FAILURE:
        return "REGULATOR_FAILURE";
    case GRP_EVENT_SAFETY_VALVE:
        return "SAFETY_VALVE";
    case GRP_EVENT_GAS_SUPPLY_LOST:
        return "GAS_SUPPLY_LOST";
    case GRP_EVENT_GAS_SUPPLY_RESTORED:
        return "GAS_SUPPLY_RESTORED";
    case GRP_EVENT_COMMAND:
        return "COMMAND";
    case GRP_EVENT_SYSTEM:
        return "SYSTEM";
    default:
        return "UNKNOWN";
    }
}

const char *grp_event_type_name(GrpEventType type)
{
    switch (type) {
    case GRP_EVENT_READING:
        return "измерение";
    case GRP_EVENT_PARAM_CHANGE:
        return "изменение уровня параметра";
    case GRP_EVENT_STATE_CHANGE:
        return "изменение состояния";
    case GRP_EVENT_LINE_SWITCH:
        return "переключение линий";
    case GRP_EVENT_REGULATOR_FAILURE:
        return "отказ регулятора";
    case GRP_EVENT_SAFETY_VALVE:
        return "срабатывание предохранительного клапана";
    case GRP_EVENT_GAS_SUPPLY_LOST:
        return "потеря газоснабжения";
    case GRP_EVENT_GAS_SUPPLY_RESTORED:
        return "восстановление газоснабжения";
    case GRP_EVENT_COMMAND:
        return "команда";
    case GRP_EVENT_SYSTEM:
        return "системное сообщение";
    default:
        return "неизвестное событие";
    }
}
