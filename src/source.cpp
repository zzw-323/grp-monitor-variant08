/**
 * @file source.cpp
 * @brief Фабрика источников и общие операции интерфейса.
 */
#include "grp/source.h"

#include "grp/util.h"

const char *grp_source_kind_name(GrpSourceKind kind)
{
    switch (kind) {
    case GRP_SOURCE_SIMULATION:
        return "simulation";
    case GRP_SOURCE_FILE:
        return "file";
    default:
        return "unknown";
    }
}

const char *grp_source_name(const GrpReadingSource *source)
{
    if (source == NULL || source->ops == NULL || source->ops->name == NULL) {
        return "неизвестный источник";
    }
    return source->ops->name;
}

GrpSourceResult grp_source_next(GrpReadingSource *source, GrpReading *out,
                                char *err, size_t errsz)
{
    if (source == NULL || source->ops == NULL || source->ops->next == NULL) {
        grp_set_error(err, errsz, "Источник измерений не инициализирован");
        return GRP_SOURCE_ERROR;
    }
    return source->ops->next(source, out, err, errsz);
}

void grp_source_destroy(GrpReadingSource *source)
{
    if (source == NULL) {
        return;
    }
    if (source->ops != NULL && source->ops->destroy != NULL) {
        source->ops->destroy(source);
    }
}

GrpReadingSource *grp_source_factory_create(GrpSourceKind kind,
                                            const GrpConfig *config,
                                            GrpSimProfile profile,
                                            const char *path,
                                            char *err, size_t errsz)
{
    switch (kind) {
    case GRP_SOURCE_SIMULATION:
        return grp_source_create_simulation(config, profile, err, errsz);
    case GRP_SOURCE_FILE:
        return grp_source_create_file(path, err, errsz);
    default:
        grp_set_error(err, errsz, "Неизвестный вид источника измерений");
        return NULL;
    }
}
