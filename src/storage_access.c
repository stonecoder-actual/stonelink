#include "storage_access.h"
#include "freertos/semphr.h"
static SemaphoreHandle_t gate;
static bool collection_active;
bool storage_access_init(void) { if(!gate) gate=xSemaphoreCreateMutex(); return gate!=NULL; }
bool storage_access_take(TickType_t timeout) { return gate && xSemaphoreTake(gate,timeout)==pdTRUE; }
void storage_access_give(void) { if(gate) xSemaphoreGive(gate); }
void storage_access_collection_active(bool active) { collection_active=active; }
bool storage_access_background_allowed(void) { return !collection_active; }
