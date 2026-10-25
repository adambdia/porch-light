#include "Schedule.h"
#include "APIClient.h"
#include "Light.h"
#include <Arduino.h>
#include <cstdint>
#include <ctime>
#include <time.h>

static const char *tz_info = "EST5EDT,M3.2.0,M11.1.0";

static time_t turnOffTime = 0;
static time_t turnOnTime = 0;
static bool useSunrise = true;
static bool useSunset = true;

static int tomorrowOffHour = 0;
static int tomorrowOffMinute = 0;

static int tomorrowOnHour = 0;
static int tomorrowOnMinute = 0;

static time_t syncTime = 0;
static const time_t SYNC_RETRY_INTERVAL = 5 * 60; // retry failed fetch in 5 min
static const uint32_t SCHEDULE_LOOP_INTERVAL = 1000;
static uint32_t lastRunTime = 0;

bool usingSunrise() { return useSunrise; }
bool usingSunset() { return useSunset; }
int getOnHour() { return tomorrowOnHour; }
int getOnMinute() { return tomorrowOnMinute; }
int getOffHour() { return tomorrowOffHour; }
int getOffMinute() { return tomorrowOffMinute; }

// sun times shift only a minute or two per day, so when the fetch fails
// reuse the previous hour:minute for the next occurrence
static time_t approximateNext(time_t now, time_t previous) {
  struct tm prev;
  localtime_r(&previous, &prev);
  return getNextOccurence(now, prev.tm_hour, prev.tm_min);
}

// might not set on/off time to follow sunset, this accounts for that
// returns false if sun times were needed but could not be fetched
bool updateSchedule() {
  time_t sunrise;
  time_t sunset;
  time_t now = time(nullptr); // current time in unix time
  bool needFetch = useSunset || useSunrise;
  bool fetched = needFetch && fetchSunTimes(&sunrise, &sunset);

  if (useSunrise)
    turnOffTime = fetched ? sunrise : approximateNext(now, turnOffTime);
  else
    turnOffTime = getNextOccurence(now, tomorrowOffHour, tomorrowOffMinute);

  if (useSunset)
    turnOnTime = fetched ? sunset : approximateNext(now, turnOnTime);
  else
    turnOnTime = getNextOccurence(now, tomorrowOnHour, tomorrowOnMinute);

  return !needFetch || fetched;
}

void updateScheduleFromWeb(struct tm onTime, struct tm offTime,
                           bool form_useSunrise, bool form_useSunset) {
  useSunrise = form_useSunrise;
  useSunset = form_useSunset;

  if (!useSunset) {
    tomorrowOnHour = onTime.tm_hour;
    tomorrowOnMinute = onTime.tm_min;
  }

  if (!useSunrise) {
    tomorrowOffHour = offTime.tm_hour;
    tomorrowOffMinute = offTime.tm_min;
  }

  // immediately update schedule, don't wait for next sync time
  updateSchedule();
}

// helper function to get a timestamp of the next  at a certain
// hour:minute:second
time_t getNextOccurence(time_t base, int hour, int minute) {
  // convert unix epoch to broken down time
  struct tm timeinfo;
  localtime_r(&base, &timeinfo);

  // next day plus offsets
  timeinfo.tm_hour = hour;
  timeinfo.tm_min = minute;
  timeinfo.tm_sec = 0;

  time_t target_today = mktime(&timeinfo);

  if (target_today <= base) {
    timeinfo.tm_mday += 1;
    return mktime(&timeinfo);
  }

  return target_today;
}

void getNextSyncTime(time_t now) {
  // next day, 10 minutes past midnight
  syncTime = getNextOccurence(now, 0, 10);
}

// config time and wait for first sync
void initSchedule() {
  configTzTime(tz_info, "pool.ntp.org");
  time_t now = time(nullptr);
  while (now < 1000000000) {
    delay(500);
    now = time(nullptr);
  }

  updateSchedule();
  getNextSyncTime(now);
}

void loopSchedule() {
  // no reason to check faster than the clock updates
  if (millis() - lastRunTime < SCHEDULE_LOOP_INTERVAL)
    return;

  time_t now = time(nullptr); // current time in unix time

  if (now > syncTime) {
    if (updateSchedule())
      getNextSyncTime(now);
    else
      syncTime = now + SYNC_RETRY_INTERVAL;
  }

  if (turnOnTime < turnOffTime) {
    // using daytime schedule
    if (now >= turnOnTime && now < turnOffTime) {
      scheduleLightOn();
    } else {
      scheduleLightOff();
    }
  } else {
    // using night time schedule
    if (now >= turnOnTime || now < turnOffTime) {
      scheduleLightOn();
    } else {
      scheduleLightOff();
    }
  }

  lastRunTime = millis();
}
