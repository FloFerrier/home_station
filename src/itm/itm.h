/**
 * @file
 */

#ifndef ITM_H
#define ITM_H

#include <stdbool.h>

bool itm_init(void);
bool itm_send(const char* format, ...);

#endif /* ITM_H */
