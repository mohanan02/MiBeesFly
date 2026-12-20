/**
 * app.h - the top of the program. main.c calls app_init() once and
 * app_loop() forever.
 *
 * >>> To run a different test, change BRINGUP_TEST below, rebuild, flash. <<<
 */
#ifndef APP_H
#define APP_H

#include "bringup.h"

/* Which bring-up test to run (see bringup.h for the list). */
#define BRINGUP_TEST   BRINGUP_I2C_SCAN

void app_init(void);
void app_loop(void);

#endif /* APP_H */
