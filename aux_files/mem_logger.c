#include "mem_logger.h"

NoxObject_memory_context* NOX_MEM_CTX = NULL;
pthread_mutex_t NOX_MEM_MTX = PTHREAD_MUTEX_INITIALIZER;