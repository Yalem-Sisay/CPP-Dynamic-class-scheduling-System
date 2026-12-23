#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

#include "change_log.h"
#include "holiday.h"
#include "models.h"
#include "utils.h"
#include "users.h"

using namespace std;

const int MAX_HOLIDAYS = 500;
const char HOLIDAY_DATA_FILE[] = "data/holidays.txt";

// NEW (ctime weekday calculation): validates Gregorian dates and returns tm_wday.
bool parseGregorianDate(const char date[], int &weekday) {
    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }

    for (int i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            return false;
        }
    }

    int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
               (date[2] - '0') * 10 + (date[3] - '0');
    int month = (date[5] - '0') * 10 + (date[6] - '0');
    int day = (date[8] - '0') * 10 + (date[9] - '0');
    if (year == 0 || month < 1 || month > 12 || day < 1 || day > 31) {
        return false;
    }

    tm calendarDate = {};
    calendarDate.tm_year = year - 1900;
    calendarDate.tm_mon = month - 1;
    calendarDate.tm_mday = day;
    calendarDate.tm_hour = 12;
    calendarDate.tm_isdst = -1;
    mktime(&calendarDate);

    if (calendarDate.tm_year != year - 1900 ||
        calendarDate.tm_mon != month - 1 ||
        calendarDate.tm_mday != day ||
        calendarDate.tm_wday < 0 || calendarDate.tm_wday > 6) {
        return false;
    }

    weekday = calendarDate.tm_wday;
    return true;
}

bool addDaysToDate(const char date[], int days, char result[11]) {
    int weekday;
    if (!parseGregorianDate(date, weekday)) {
        return false;
    }

    int year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
               (date[2] - '0') * 10 + (date[3] - '0');
    int month = (date[5] - '0') * 10 + (date[6] - '0');
    int day = (date[8] - '0') * 10 + (date[9] - '0');

    tm calendarDate = {};
    calendarDate.tm_year = year - 1900;
    calendarDate.tm_mon = month - 1;
    calendarDate.tm_mday = day + days;
    calendarDate.tm_hour = 12;
    calendarDate.tm_isdst = -1;
    mktime(&calendarDate);

    int resultYear = calendarDate.tm_year + 1900;
    int resultMonth = calendarDate.tm_mon + 1;
    int resultDay = calendarDate.tm_mday;
    if (resultYear < 1 || resultYear > 9999 || resultMonth < 1 ||
        resultMonth > 12 || resultDay < 1 || resultDay > 31) {
        return false;
    }

    snprintf(result, 11, "%04d-%02d-%02d", resultYear, resultMonth, resultDay);
    return true;
}

bool ensureHolidayFile(ifstream &input) {
    input.open(HOLIDAY_DATA_FILE);
    if (input.is_open()) {
        return true;
    }

    // NEW (holiday file storage): creates an empty data file on first use.
    ofstream createFile(HOLIDAY_DATA_FILE, ios::app);
    if (!createFile) {
        cout << "Error: could not create " << HOLIDAY_DATA_FILE << "." << endl;
        return false;
    }
    createFile.close();

    input.clear();
    input.open(HOLIDAY_DATA_FILE);
    if (!input.is_open()) {
        cout << "Error: could not open " << HOLIDAY_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool findHolidayDate(const Holiday holidays[], int count, const char date[]) {
    for (int i = 0; i < count; i++) {
        if (strcmp(holidays[i].date, date) == 0) {
            return true;
        }
    }
    return false;
}

bool loadHolidays(Holiday holidays[], int &count) {
    ifstream input;
    if (!ensureHolidayFile(input)) {
        return false;
    }

    count = 0;
    string line;
    while (getline(input, line)) {
        size_t separator = line.find('|');
        if (separator != 10 || line.find('|', separator + 1) != string::npos ||
            line.length() <= separator + 1 ||
            line.length() - separator - 1 >= sizeof(holidays[count].name)) {
            cout << "Error: invalid holiday data in " << HOLIDAY_DATA_FILE
                 << " near line " << (count + 1) << "." << endl;
            return false;
        }

        string date = line.substr(0, separator);
        int weekday;
        if (!parseGregorianDate(date.c_str(), weekday) ||
            findHolidayDate(holidays, count, date.c_str())) {
            cout << "Error: invalid or repeated holiday date in "
                 << HOLIDAY_DATA_FILE << " near line " << (count + 1) << "." << endl;
            return false;
        }

        if (count == MAX_HOLIDAYS) {
            cout << "Error: " << HOLIDAY_DATA_FILE << " contains more than "
                 << MAX_HOLIDAYS << " holidays." << endl;
            return false;
        }

        for (int i = 0; i < 10; i++) {
            holidays[count].date[i] = date[i];
        }
        holidays[count].date[10] = '\0';

        string name = line.substr(separator + 1);
        for (size_t i = 0; i < name.length(); i++) {
            holidays[count].name[i] = name[i];
        }
        holidays[count].name[name.length()] = '\0';
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << HOLIDAY_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool saveHolidays(const Holiday holidays[], int count) {
    ofstream output(HOLIDAY_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << HOLIDAY_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << holidays[i].date << "|" << holidays[i].name << '\n';
    }

    if (!output) {
        cout << "Error: could not finish writing "
             << HOLIDAY_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool lookupHoliday(const char date[], char name[], int nameSize, bool &found) {
    Holiday holidays[MAX_HOLIDAYS];
    int count = 0;
    if (!loadHolidays(holidays, count)) {
        return false;
    }

    found = false;
    for (int i = 0; i < count; i++) {
        if (strcmp(holidays[i].date, date) == 0) {
            size_t nameLength = strlen(holidays[i].name);
            if (nameLength >= static_cast<size_t>(nameSize)) {
                cout << "Error: holiday name is too long to display." << endl;
                return false;
            }
            strcpy(name, holidays[i].name);
            found = true;
            break;
        }
    }
    return true;
}

bool readHolidayDate(char date[]) {
    string input;
    while (true) {
        cout << "Enter holiday date (YYYY-MM-DD): ";
        if (!getline(cin, input)) {
            return false;
        }

        int weekday;
        if (!parseGregorianDate(input.c_str(), weekday)) {
            cout << "Enter a valid Gregorian date in YYYY-MM-DD format." << endl;
            continue;
        }

        for (int i = 0; i < 10; i++) {
            date[i] = input[i];
        }
        date[10] = '\0';
        return true;
    }
}

bool readHolidayName(char name[], int nameSize) {
    string input;
    while (true) {
        cout << "Enter holiday name: ";
        if (!getline(cin, input)) {
            return false;
        }

        if (input.empty() || input.length() >= static_cast<size_t>(nameSize) ||
            input.find('|') != string::npos) {
            cout << "Name must contain 1 to " << (nameSize - 1)
                 << " characters and cannot contain |." << endl;
            continue;
        }

        for (size_t i = 0; i < input.length(); i++) {
            name[i] = input[i];
        }
        name[input.length()] = '\0';
        return true;
    }
}

bool addHoliday(Holiday holidays[], int &count) {
    if (count == MAX_HOLIDAYS) {
        cout << "Holiday list is full (" << MAX_HOLIDAYS << " holidays)." << endl;
        return true;
    }

    Holiday holiday;
    if (!readHolidayDate(holiday.date)) {
        return false;
    }
    if (findHolidayDate(holidays, count, holiday.date)) {
        cout << "A holiday already exists for that date." << endl;
        return true;
    }
    if (!readHolidayName(holiday.name, sizeof(holiday.name))) {
        return false;
    }

    holidays[count] = holiday;
    if (saveHolidays(holidays, count + 1)) {
        count++;
        cout << "Holiday added." << endl;
    }
    return true;
}

void viewHolidays(const Holiday holidays[], int count) {
    if (count == 0) {
        cout << "No holidays have been added." << endl;
        return;
    }

    cout << "\nHolidays" << endl;
    for (int i = 0; i < count; i++) {
        cout << holidays[i].date << " | " << holidays[i].name << endl;
    }
}

bool deleteHoliday(Holiday holidays[], int &count) {
    char date[11];
    if (!readHolidayDate(date)) {
        return false;
    }

    int holidayIndex = -1;
    for (int i = 0; i < count; i++) {
        if (strcmp(holidays[i].date, date) == 0) {
            holidayIndex = i;
            break;
        }
    }
    if (holidayIndex == -1) {
        cout << "Holiday not found." << endl;
        return true;
    }

    Holiday deletedHoliday = holidays[holidayIndex];
    for (int i = holidayIndex; i < count - 1; i++) {
        holidays[i] = holidays[i + 1];
    }

    if (saveHolidays(holidays, count - 1)) {
        count--;
        cout << "Holiday deleted." << endl;
    } else {
        for (int i = count - 1; i > holidayIndex; i--) {
            holidays[i] = holidays[i - 1];
        }
        holidays[holidayIndex] = deletedHoliday;
    }
    return true;
}

bool manageHolidays() {
    Holiday holidays[MAX_HOLIDAYS];
    int count = 0;
    if (!loadHolidays(holidays, count)) {
        return true;
    }

    int choice;
    while (true) {
        cout << "\nHoliday Management" << endl;
        cout << "1. Add holiday" << endl;
        cout << "2. View holidays" << endl;
        cout << "3. Delete holiday" << endl;
        cout << "4. Back" << endl;
        cout << "5. Logout" << endl;

        if (!getMenuChoice(1, 5, choice)) {
            return false;
        }

        if (choice == 1) {
            if (!beginChange("Add holiday") ||
                !completeChange(addHoliday(holidays, count))) {
                return false;
            }
        } else if (choice == 2) {
            viewHolidays(holidays, count);
        } else if (choice == 3) {
            if (!beginChange("Delete holiday") ||
                !completeChange(deleteHoliday(holidays, count))) {
                return false;
            }
        } else if (choice == 4) {
            return true;
        } else {
            logoutRequested = true;
            return true;
        }
    }
}
