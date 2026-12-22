/**
 * @file event.h
 * @brief События, шина событий и интерфейс наблюдателей (паттерн Observer).
 */
#ifndef GRP_EVENT_H
#define GRP_EVENT_H

#include "grp/types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Тип события журнала. */
typedef enum GrpEventType {
    GRP_EVENT_READING = 0,          /**< Зафиксировано измерение. */
    GRP_EVENT_PARAM_CHANGE,         /**< Изменился уровень состояния датчика. */
    GRP_EVENT_STATE_CHANGE,         /**< Изменилось итоговое состояние ГРП. */
    GRP_EVENT_LINE_SWITCH,          /**< Переключение рабочей/резервной линии. */
    GRP_EVENT_REGULATOR_FAILURE,    /**< Отказ регулятора. */
    GRP_EVENT_SAFETY_VALVE,         /**< Срабатывание предохранительного клапана. */
    GRP_EVENT_GAS_SUPPLY_LOST,      /**< Потеря газоснабжения. */
    GRP_EVENT_GAS_SUPPLY_RESTORED,  /**< Восстановление газоснабжения. */
    GRP_EVENT_COMMAND,              /**< Команда пользователя. */
    GRP_EVENT_SYSTEM                /**< Системное сообщение. */
} GrpEventType;

/** Событие, публикуемое подписчикам. */
typedef struct GrpEvent {
    uint64_t id;                         /**< Порядковый номер события. */
    double timestamp_s;                  /**< Время события, с. */
    GrpEventType type;                   /**< Тип события. */
    GrpStatus severity;                  /**< Уровень события. */
    char message[GRP_MESSAGE_SIZE];      /**< Текстовое описание. */
} GrpEvent;

struct GrpObserver;

/** Указатели операций наблюдателя. */
typedef struct GrpObserverOps {
    void (*on_event)(struct GrpObserver *observer, const GrpEvent *event);
    void (*destroy)(struct GrpObserver *observer);
} GrpObserverOps;

/** Базовый тип наблюдателя. */
typedef struct GrpObserver {
    const GrpObserverOps *ops; /**< Операции наблюдателя. */
    void *impl;                /**< Состояние наблюдателя. */
} GrpObserver;

/** Шина событий (Subject в паттерне Observer). */
typedef struct GrpEventBus {
    GrpObserver **observers; /**< Массив подписчиков. */
    size_t count;            /**< Число подписчиков. */
    size_t capacity;         /**< Ёмкость массива. */
} GrpEventBus;

/** Создать шину событий. */
GrpEventBus *grp_event_bus_create(void);
/** Уничтожить шину и всех её подписчиков. */
void grp_event_bus_destroy(GrpEventBus *bus);

/**
 * Подписать наблюдателя. Шина забирает владение объектом observer.
 * @return false при нехватке памяти (observer не освобождается).
 */
bool grp_event_bus_subscribe(GrpEventBus *bus, GrpObserver *observer);

/** Опубликовать событие всем подписчикам. */
void grp_event_bus_publish(GrpEventBus *bus, const GrpEvent *event);

/** Текущее число подписчиков. */
size_t grp_event_bus_subscriber_count(const GrpEventBus *bus);

/** Машинный код типа события. */
const char *grp_event_type_code(GrpEventType type);
/** Русское наименование типа события. */
const char *grp_event_type_name(GrpEventType type);

#ifdef __cplusplus
}
#endif

#endif /* GRP_EVENT_H */
