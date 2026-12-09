#ifndef ZC_WORLD_SNAPSHOT_H
#define ZC_WORLD_SNAPSHOT_H
#include "world.h"
#include <stddef.h>
/* Caller frees packed data. Restore changes a live initialized world only
 * after all records, paths and checksum have been validated. */
int zc_world_pack(const ZCWorld *world,void **data,size_t *size);
int zc_world_unpack(ZCWorld *world,const void *data,size_t size);
#endif
