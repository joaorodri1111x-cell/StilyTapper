#pragma once
#include <stdbool.h>
#include <stddef.h>
bool update_check(char *latest, size_t size); /* true if the release version differs */
bool update_install(void);
