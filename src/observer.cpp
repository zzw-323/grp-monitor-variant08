/**
 * @file observer.cpp
 * @brief Наблюдатели для консоли и текстового файла.
 */
#include "grp/observer.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "grp/util.h"

typedef struct GrpConsoleObserverImpl {
    FILE *stream;
    bool print_readings;
} GrpConsoleObserverImpl;

typedef struct GrpFileObserverImpl {
    FILE *file;
} GrpFileObserverImpl;

static void console_on_event(GrpObserver *observer, const GrpEvent *event)
{
    GrpConsoleObserverImpl *impl;

    if (observer == NULL || observer->impl == NULL || event == NULL) {
        return;
    }
    impl = (GrpConsoleObserverImpl *)observer->impl;
    if (impl->stream == NULL) {
        return;
    }
    if (event->type == GRP_EVENT_READING && !impl->print_readings) {
        return;
    }

    if (event->type == GRP_EVENT_READING) {
        (void)fprintf(impl->stream, "[t=%10.3f с] %s\n", event->timestamp_s, event->message);
    } else {
        (void)fprintf(impl->stream, "[t=%10.3f с] [%-13s] %s\n",
                      event->timestamp_s, grp_status_code(event->severity), event->message);
    }
    (void)fflush(impl->stream);
}

static void console_destroy(GrpObserver *observer)
{
    if (observer == NULL) {
        return;
    }
    free(observer->impl);
    observer->impl = NULL;
    free(observer);
}

static const GrpObserverOps g_console_ops = {
    console_on_event,
    console_destroy
};

GrpObserver *grp_console_observer_create(FILE *stream, bool print_readings)
{
    GrpObserver *observer;
    GrpConsoleObserverImpl *impl;

    if (stream == NULL) {
        return NULL;
    }

    observer = (GrpObserver *)calloc(1U, sizeof(*observer));
    impl = (GrpConsoleObserverImpl *)calloc(1U, sizeof(*impl));
    if (observer == NULL || impl == NULL) {
        free(observer);
        free(impl);
        return NULL;
    }

    impl->stream = stream;
    impl->print_readings = print_readings;
    observer->ops = &g_console_ops;
    observer->impl = impl;
    return observer;
}

static void file_on_event(GrpObserver *observer, const GrpEvent *event)
{
    GrpFileObserverImpl *impl;

    if (observer == NULL || observer->impl == NULL || event == NULL) {
        return;
    }
    impl = (GrpFileObserverImpl *)observer->impl;
    if (impl->file == NULL) {
        return;
    }

    (void)fprintf(impl->file, "%06llu\t%.3f\t%s\t%s\t%s\n",
                  (unsigned long long)event->id, event->timestamp_s,
                  grp_event_type_code(event->type),
                  grp_status_code(event->severity),
                  event->message);
    (void)fflush(impl->file);
}

static void file_destroy(GrpObserver *observer)
{
    GrpFileObserverImpl *impl;

    if (observer == NULL) {
        return;
    }
    impl = (GrpFileObserverImpl *)observer->impl;
    if (impl != NULL) {
        if (impl->file != NULL) {
            fclose(impl->file);
        }
        free(impl);
    }
    observer->impl = NULL;
    free(observer);
}

static const GrpObserverOps g_file_ops = {
    file_on_event,
    file_destroy
};

GrpObserver *grp_file_observer_create(const char *path, char *err, size_t errsz)
{
    GrpObserver *observer;
    GrpFileObserverImpl *impl;
    FILE *file;

    if (path == NULL || path[0] == '\0') {
        grp_set_error(err, errsz, "Не задан путь к журналу");
        return NULL;
    }

    file = fopen(path, "w");
    if (file == NULL) {
        grp_set_error(err, errsz, "Не удалось открыть журнал '%s' для записи: %s",
                      path, strerror(errno));
        return NULL;
    }

    observer = (GrpObserver *)calloc(1U, sizeof(*observer));
    impl = (GrpFileObserverImpl *)calloc(1U, sizeof(*impl));
    if (observer == NULL || impl == NULL) {
        fclose(file);
        free(observer);
        free(impl);
        grp_set_error(err, errsz, "Недостаточно памяти для журнала");
        return NULL;
    }

    impl->file = file;
    (void)fprintf(file, "# Журнал системы мониторинга ГРП (вариант 08)\n");
    (void)fprintf(file, "# Формат: id<TAB>time_s<TAB>event<TAB>severity<TAB>message\n");

    observer->ops = &g_file_ops;
    observer->impl = impl;
    return observer;
}
