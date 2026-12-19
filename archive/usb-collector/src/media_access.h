#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "archive_naming.h"
// Selector is a canonical relative archive path, never an arbitrary VFS path.
bool media_access_path(const char *selector,char *path,size_t capacity,archive_asset_t *asset);
// Empty header means entire file. Rejects malformed/multiple/unsatisfiable ranges.
bool media_access_range(const char *header,uint64_t bytes,uint64_t *first,uint64_t *length);
