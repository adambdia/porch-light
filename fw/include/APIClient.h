#include <time.h>

#ifndef APICLIENT_H
#define APICLIENT_H

void initAPIClient();
bool fetchSunTimes(time_t *sunrise, time_t *sunset);

#endif
