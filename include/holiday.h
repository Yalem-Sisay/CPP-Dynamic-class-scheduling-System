#ifndef HOLIDAY_H
#define HOLIDAY_H

bool manageHolidays();
bool parseGregorianDate(const char date[], int &weekday);
bool addDaysToDate(const char date[], int days, char result[11]);
bool lookupHoliday(const char date[], char name[], int nameSize, bool &found);

#endif
