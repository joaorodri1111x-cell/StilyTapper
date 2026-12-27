#pragma once
#include <stdbool.h>
#include <stddef.h>
typedef enum {
    UPDATE_CHECK_FAILED,
    UPDATE_CHECK_CURRENT,
    UPDATE_CHECK_AVAILABLE
} UpdateCheckResult;

UpdateCheckResult update_check(char *latest, size_t size);
bool update_install(void);
