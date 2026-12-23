#include <climits>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "change_log.h"
#include "group.h"
#include "holiday.h"
#include "models.h"
#include "room.h"
#include "session.h"
#include "teacher_data.h"
#include "utils.h"
#include "users.h"

using namespace std;

const char SESSION_DATA_FILE[] = "data/classes.txt";
const char CLASS_STATUS_DATA_FILE[] = "data/class_status.txt";
const int FIRST_CLASS_MINUTE = 8 * 60;
const int LAST_CLASS_MINUTE = 17 * 60;
const char *WEEKDAY_NAMES[] = {
    "Monday", "Tuesday", "Wednesday", "Thursday", "Friday"
};

struct RescheduleSuggestion {
    int weekday;
    int startMinutes;
    int endMinutes;
    int roomId;
};

// NEW (string parsing): validates complete numeric fields read from the class file.
bool parseStoredSessionNumber(const string &line, int &number) {
    istringstream input(line);
    char extraCharacter;

    return (input >> number) && !(input >> extraCharacter);
}

int findSessionById(const ClassSession sessions[], int count, int id) {
    for (int i = 0; i < count; i++) {
        if (sessions[i].id == id) {
            return i;
        }
    }

    return -1;
}

// NEW (HH:MM parsing): converts a valid 24-hour time into minutes since midnight.
bool parseSessionTime(const string &time, int &minutes) {
    if (time.length() != 5 || time[2] != ':' ||
        time[0] < '0' || time[0] > '9' ||
        time[1] < '0' || time[1] > '9' ||
        time[3] < '0' || time[3] > '9' ||
        time[4] < '0' || time[4] > '9') {
        return false;
    }

    int hours = (time[0] - '0') * 10 + (time[1] - '0');
    int minutePart = (time[3] - '0') * 10 + (time[4] - '0');
    if (hours > 23 || minutePart > 59) {
        return false;
    }

    minutes = hours * 60 + minutePart;
    return true;
}

void formatSessionTime(int minutes, char value[6]) {
    snprintf(value, 6, "%02d:%02d", minutes / 60, minutes % 60);
}

bool openClassStatusFile(ifstream &input) {
    input.open(CLASS_STATUS_DATA_FILE);
    if (input.is_open()) {
        return true;
    }

    // NEW (weekly class status storage): create the one-week status file on first use.
    ofstream createFile(CLASS_STATUS_DATA_FILE, ios::app);
    if (!createFile) {
        cout << "Error: could not create " << CLASS_STATUS_DATA_FILE << "." << endl;
        return false;
    }
    createFile.close();
    input.clear();
    input.open(CLASS_STATUS_DATA_FILE);
    if (!input.is_open()) {
        cout << "Error: could not open " << CLASS_STATUS_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

int findClassStatus(const ClassStatus statuses[], int count, int classId,
                    const char date[]) {
    for (int i = 0; i < count; i++) {
        if (statuses[i].classId == classId &&
            strcmp(statuses[i].date, date) == 0) {
            return i;
        }
    }
    return -1;
}

bool loadClassStatuses(ClassStatus statuses[], int &count) {
    ifstream input;
    if (!openClassStatusFile(input)) {
        return false;
    }

    count = 0;
    string line;
    while (getline(input, line)) {
        size_t firstSeparator = line.find('|');
        size_t secondSeparator = line.find('|', firstSeparator + 1);
        if (firstSeparator == string::npos ||
            secondSeparator == string::npos ||
            line.find('|', secondSeparator + 1) != string::npos) {
            cout << "Error: invalid class status data in "
                 << CLASS_STATUS_DATA_FILE << " near record "
                 << (count + 1) << "." << endl;
            return false;
        }

        string classIdText = line.substr(0, firstSeparator);
        string dateText = line.substr(firstSeparator + 1,
                                      secondSeparator - firstSeparator - 1);
        string statusText = line.substr(secondSeparator + 1);
        ClassStatus status;
        int weekday;
        if (!parseStoredSessionNumber(classIdText, status.classId) ||
            status.classId <= 0 || dateText.length() != 10 ||
            !parseGregorianDate(dateText.c_str(), weekday) ||
            weekday == 0 || weekday == 6 ||
            (statusText != "Confirmed" && statusText != "Cancelled")) {
            cout << "Error: invalid class status data in "
                 << CLASS_STATUS_DATA_FILE << " near record "
                 << (count + 1) << "." << endl;
            return false;
        }
        if (count == MAX_CLASS_STATUSES) {
            cout << "Error: " << CLASS_STATUS_DATA_FILE << " contains more than "
                 << MAX_CLASS_STATUSES << " records." << endl;
            return false;
        }
        for (int i = 0; i < 10; i++) {
            status.date[i] = dateText[i];
        }
        status.date[10] = '\0';
        for (size_t i = 0; i < statusText.length(); i++) {
            status.status[i] = statusText[i];
        }
        status.status[statusText.length()] = '\0';
        if (findClassStatus(statuses, count, status.classId, status.date) != -1) {
            cout << "Error: duplicate class and date in "
                 << CLASS_STATUS_DATA_FILE << "." << endl;
            return false;
        }
        statuses[count] = status;
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << CLASS_STATUS_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool saveClassStatuses(const ClassStatus statuses[], int count) {
    ofstream output(CLASS_STATUS_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << CLASS_STATUS_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << statuses[i].classId << "|"
               << statuses[i].date << "|"
               << statuses[i].status << '\n';
    }
    if (!output) {
        cout << "Error: could not finish writing "
             << CLASS_STATUS_DATA_FILE << "." << endl;
        return false;
    }
    return true;
}

bool setClassStatus(int classId, const char date[], const char statusText[]) {
    ClassStatus statuses[MAX_CLASS_STATUSES];
    int count = 0;
    if (!loadClassStatuses(statuses, count)) {
        return false;
    }

    int statusIndex = findClassStatus(statuses, count, classId, date);
    if (statusIndex == -1) {
        if (count == MAX_CLASS_STATUSES) {
            cout << "Class status list is full (" << MAX_CLASS_STATUSES
                 << " records)." << endl;
            return false;
        }
        statusIndex = count;
        statuses[count].classId = classId;
        for (int i = 0; i < 10; i++) {
            statuses[count].date[i] = date[i];
        }
        statuses[count].date[10] = '\0';
        count++;
    }

    size_t statusLength = strlen(statusText);
    if (statusLength >= sizeof(statuses[statusIndex].status)) {
        cout << "Error: invalid class status." << endl;
        return false;
    }
    strcpy(statuses[statusIndex].status, statusText);
    return saveClassStatuses(statuses, count);
}

bool updateClassStatusIds(int oldClassId, int newClassId) {
    ClassStatus statuses[MAX_CLASS_STATUSES];
    int count = 0;
    if (!loadClassStatuses(statuses, count)) {
        return false;
    }

    bool updated = false;
    for (int i = 0; i < count; i++) {
        if (statuses[i].classId == oldClassId) {
            statuses[i].classId = newClassId;
            updated = true;
        }
    }
    if (!updated) {
        return true;
    }
    return saveClassStatuses(statuses, count);
}

bool deleteClassStatuses(int classId) {
    ClassStatus statuses[MAX_CLASS_STATUSES];
    int count = 0;
    if (!loadClassStatuses(statuses, count)) {
        return false;
    }

    int newCount = 0;
    for (int i = 0; i < count; i++) {
        if (statuses[i].classId != classId) {
            statuses[newCount] = statuses[i];
            newCount++;
        }
    }
    if (newCount == count) {
        return true;
    }
    return saveClassStatuses(statuses, newCount);
}

bool loadSessions(ClassSession sessions[], int &count) {
    ifstream input(SESSION_DATA_FILE);

    if (!input.is_open()) {
        ofstream createFile(SESSION_DATA_FILE, ios::app);
        if (!createFile) {
            cout << "Error: could not create " << SESSION_DATA_FILE << "." << endl;
            return false;
        }
        createFile.close();
        input.open(SESSION_DATA_FILE);
        if (!input.is_open()) {
            cout << "Error: could not open " << SESSION_DATA_FILE << "." << endl;
            return false;
        }
    }

    count = 0;
    string idLine;

    while (getline(input, idLine)) {
        ClassSession session;
        string subjectLine;
        string teacherLine;
        string roomLine;
        string groupLine;
        string weekdayLine;
        string startTimeLine;
        string endTimeLine;
        int startMinutes;
        int endMinutes;

        if (!parseStoredSessionNumber(idLine, session.id) || session.id <= 0 ||
            !getline(input, subjectLine) || subjectLine.empty() ||
            subjectLine.length() >= sizeof(session.subject) ||
            !getline(input, teacherLine) ||
            !parseStoredSessionNumber(teacherLine, session.teacherId) ||
            session.teacherId <= 0 ||
            !getline(input, roomLine) ||
            !parseStoredSessionNumber(roomLine, session.roomId) ||
            session.roomId <= 0 ||
            !getline(input, groupLine) ||
            !parseStoredSessionNumber(groupLine, session.studentGroupId) ||
            session.studentGroupId <= 0 || !getline(input, weekdayLine)) {
            cout << "Error: invalid class data in " << SESSION_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }

        int storedWeekday;
        if (parseStoredSessionNumber(weekdayLine, storedWeekday) &&
            storedWeekday >= 1 && storedWeekday <= 5) {
            session.weekday = storedWeekday - 1;
            if (!getline(input, startTimeLine)) {
                cout << "Error: invalid class data in " << SESSION_DATA_FILE
                     << " near record " << (count + 1) << "." << endl;
                return false;
            }
        } else {
            // NEW (legacy session compatibility): old records are kept on Monday.
            session.weekday = 0;
            startTimeLine = weekdayLine;
        }

        if (!parseSessionTime(startTimeLine, startMinutes) ||
            !getline(input, endTimeLine) ||
            !parseSessionTime(endTimeLine, endMinutes) ||
            startMinutes < FIRST_CLASS_MINUTE ||
            endMinutes > LAST_CLASS_MINUTE ||
            endMinutes <= startMinutes) {
            cout << "Error: invalid class data in " << SESSION_DATA_FILE
                 << " near record " << (count + 1) << "." << endl;
            return false;
        }

        if (count == MAX_SESSIONS) {
            cout << "Error: " << SESSION_DATA_FILE << " contains more than "
                 << MAX_SESSIONS << " classes." << endl;
            return false;
        }

        if (findSessionById(sessions, count, session.id) != -1) {
            cout << "Error: duplicate class ID " << session.id
                 << " in " << SESSION_DATA_FILE << "." << endl;
            return false;
        }

        for (size_t i = 0; i < subjectLine.length(); i++) {
            session.subject[i] = subjectLine[i];
        }
        session.subject[subjectLine.length()] = '\0';
        for (int i = 0; i < 6; i++) {
            session.startTime[i] = startTimeLine[i];
            session.endTime[i] = endTimeLine[i];
        }

        sessions[count] = session;
        count++;
    }

    if (input.bad()) {
        cout << "Error: could not read " << SESSION_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool getClassList(ClassSession sessions[], int &count) {
    return loadSessions(sessions, count);
}

bool getClassStatusList(ClassStatus statuses[], int &count) {
    return loadClassStatuses(statuses, count);
}

bool saveSessions(const ClassSession sessions[], int count) {
    ofstream output(SESSION_DATA_FILE, ios::trunc);
    if (!output.is_open()) {
        cout << "Error: could not write " << SESSION_DATA_FILE << "." << endl;
        return false;
    }

    for (int i = 0; i < count; i++) {
        output << sessions[i].id << '\n'
               << sessions[i].subject << '\n'
               << sessions[i].teacherId << '\n'
               << sessions[i].roomId << '\n'
               << sessions[i].studentGroupId << '\n'
               << (sessions[i].weekday + 1) << '\n'
               << sessions[i].startTime << '\n'
               << sessions[i].endTime << '\n';
    }

    if (!output) {
        cout << "Error: could not finish writing " << SESSION_DATA_FILE << "." << endl;
        return false;
    }

    return true;
}

bool readSessionText(const char *prompt, char value[], int valueSize) {
    string input;

    while (true) {
        cout << prompt;
        if (!getline(cin, input)) {
            return false;
        }

        if (input.empty() || input.length() >= static_cast<size_t>(valueSize)) {
            cout << "This field must contain 1 to " << (valueSize - 1)
                 << " characters." << endl;
            continue;
        }

        for (size_t i = 0; i < input.length(); i++) {
            value[i] = input[i];
        }
        value[input.length()] = '\0';
        return true;
    }
}

bool readSessionTime(const char *prompt, char value[], int minimumMinutes,
                     bool startTime) {
    string input;

    while (true) {
        cout << prompt;
        if (!getline(cin, input)) {
            return false;
        }

        int minutes;
        if (!parseSessionTime(input, minutes) ||
            (startTime && (minutes < FIRST_CLASS_MINUTE ||
                           minutes >= LAST_CLASS_MINUTE)) ||
            (!startTime && (minutes <= minimumMinutes ||
                            minutes > LAST_CLASS_MINUTE))) {
            cout << "Classes must be scheduled between 08:00 and 17:00, "
                 << "with the end time later than the start time." << endl;
            continue;
        }

        for (int i = 0; i < 5; i++) {
            value[i] = input[i];
        }
        value[5] = '\0';
        return true;
    }
}

bool readSessionWeekday(int &weekday) {
    cout << "Class weekdays:" << endl;
    for (int i = 0; i < 5; i++) {
        cout << (i + 1) << ". " << WEEKDAY_NAMES[i] << endl;
    }

    int choice;
    if (!getIntegerInput("Choose a weekday: ", 1, 5, choice)) {
        return false;
    }
    weekday = choice - 1;
    return true;
}

bool validateSessionReferences(const ClassSession &session) {
    bool teacherExists;
    if (!teacherIdExists(session.teacherId, teacherExists)) {
        return false;
    }
    if (!teacherExists) {
        cout << "Teacher ID " << session.teacherId << " does not exist." << endl;
        return false;
    }

    int roomCapacity;
    bool roomExists;
    if (!getRoomCapacity(session.roomId, roomCapacity, roomExists)) {
        return false;
    }
    if (!roomExists) {
        cout << "Room ID " << session.roomId << " does not exist." << endl;
        return false;
    }

    int groupSize;
    bool groupExists;
    if (!getGroupSize(session.studentGroupId, groupSize, groupExists)) {
        return false;
    }
    if (!groupExists) {
        cout << "Student group ID " << session.studentGroupId
             << " does not exist." << endl;
        return false;
    }
    if (roomCapacity < groupSize) {
        cout << "Conflict: the room is too small for this student group."
             << endl;
        return false;
    }

    return true;
}

bool hasClassConflicts(const ClassSession sessions[], int count,
                       const ClassSession &candidate, int excludedIndex,
                       bool reportConflicts) {
    int startMinutes;
    int endMinutes;
    parseSessionTime(candidate.startTime, startMinutes);
    parseSessionTime(candidate.endTime, endMinutes);

    bool conflict = false;
    for (int i = 0; i < count; i++) {
        if (i == excludedIndex || sessions[i].weekday != candidate.weekday) {
            continue;
        }

        int existingStart;
        int existingEnd;
        if (!parseSessionTime(sessions[i].startTime, existingStart) ||
            !parseSessionTime(sessions[i].endTime, existingEnd)) {
            if (reportConflicts) {
                cout << "Error: invalid time in existing class ID "
                     << sessions[i].id << "." << endl;
            }
            return true;
        }

        if (startMinutes >= existingEnd || existingStart >= endMinutes) {
            continue;
        }

        if (sessions[i].teacherId == candidate.teacherId) {
            if (reportConflicts) {
                cout << "Conflict: the teacher already has a class at that time."
                     << endl;
            }
            conflict = true;
        }
        if (sessions[i].roomId == candidate.roomId) {
            if (reportConflicts) {
                cout << "Conflict: the room is already booked at that time."
                     << endl;
            }
            conflict = true;
        }
        if (sessions[i].studentGroupId == candidate.studentGroupId) {
            if (reportConflicts) {
                cout << "Conflict: the student group already has a class at that time."
                     << endl;
            }
            conflict = true;
        }
    }
    return conflict;
}

bool validateClassSchedule(const ClassSession sessions[], int count,
                           const ClassSession &candidate, int excludedIndex) {
    int startMinutes;
    int endMinutes;
    if (candidate.weekday < 0 || candidate.weekday >= 5 ||
        !parseSessionTime(candidate.startTime, startMinutes) ||
        !parseSessionTime(candidate.endTime, endMinutes) ||
        startMinutes < FIRST_CLASS_MINUTE ||
        startMinutes >= LAST_CLASS_MINUTE ||
        endMinutes > LAST_CLASS_MINUTE ||
        endMinutes <= startMinutes) {
        cout << "Conflict: choose Monday to Friday, 08:00-17:00, "
             << "and an end time later than the start time." << endl;
        return false;
    }

    if (!validateSessionReferences(candidate)) {
        return false;
    }

    return !hasClassConflicts(sessions, count, candidate, excludedIndex, true);
}

bool addSession(ClassSession sessions[], int &count, int teacherId) {
    if (count == MAX_SESSIONS) {
        cout << "Class list is full (" << MAX_SESSIONS << " classes)." << endl;
        return true;
    }

    ClassSession session;
    if (!getIntegerInput("Enter class ID: ", 1, INT_MAX, session.id)) {
        return false;
    }

    if (findSessionById(sessions, count, session.id) != -1) {
        cout << "A class with that ID already exists." << endl;
        return true;
    }

    if (!readSessionText("Enter subject: ", session.subject,
                         sizeof(session.subject))) {
        return false;
    }
    if (teacherId == 0) {
        if (!getIntegerInput("Enter teacher ID: ", 1, INT_MAX, session.teacherId)) {
            return false;
        }
    } else {
        session.teacherId = teacherId;
    }

    if (!getIntegerInput("Enter room ID: ", 1, INT_MAX, session.roomId) ||
        !getIntegerInput("Enter student group ID: ", 1, INT_MAX,
                         session.studentGroupId) ||
        !readSessionWeekday(session.weekday)) {
        return false;
    }

    if (!readSessionTime("Enter start time (HH:MM): ", session.startTime, 0, true)) {
        return false;
    }

    int startMinutes;
    parseSessionTime(session.startTime, startMinutes);
    if (!readSessionTime("Enter end time (HH:MM): ", session.endTime,
                         startMinutes, false)) {
        return false;
    }

    if (!validateClassSchedule(sessions, count, session, -1)) {
        return true;
    }

    sessions[count] = session;
    if (saveSessions(sessions, count + 1)) {
        count++;
        cout << "Class added." << endl;
    }

    return true;
}

void viewSessions(const ClassSession sessions[], int count, int teacherId) {
    bool hasClasses = false;
    for (int i = 0; i < count; i++) {
        if (teacherId == 0 || sessions[i].teacherId == teacherId) {
            hasClasses = true;
            break;
        }
    }
    if (!hasClasses) {
        cout << "No classes have been added." << endl;
        return;
    }

    cout << "\nClasses" << endl;
    for (int i = 0; i < count; i++) {
        if (teacherId != 0 && sessions[i].teacherId != teacherId) {
            continue;
        }
        cout << "ID: " << sessions[i].id
             << " | Subject: " << sessions[i].subject
             << " | Teacher ID: " << sessions[i].teacherId
             << " | Room ID: " << sessions[i].roomId
             << " | Group ID: " << sessions[i].studentGroupId
             << " | Day: " << WEEKDAY_NAMES[sessions[i].weekday]
             << " | Time: " << sessions[i].startTime
             << "-" << sessions[i].endTime << endl;
    }
}

bool editSession(ClassSession sessions[], int count, int teacherId) {
    int id;
    if (!getIntegerInput("Enter the ID of the class to edit: ", 1, INT_MAX, id)) {
        return false;
    }

    int sessionIndex = findSessionById(sessions, count, id);
    if (sessionIndex == -1) {
        cout << "Class not found." << endl;
        return true;
    }
    if (teacherId != 0 && sessions[sessionIndex].teacherId != teacherId) {
        cout << "You can only edit your own classes." << endl;
        return true;
    }

    ClassSession updatedSession = sessions[sessionIndex];
    int updatedId;

    while (true) {
        if (!getIntegerInput("Enter the new class ID: ", 1, INT_MAX, updatedId)) {
            return false;
        }

        int duplicateIndex = findSessionById(sessions, count, updatedId);
        if (duplicateIndex != -1 && duplicateIndex != sessionIndex) {
            cout << "A class with that ID already exists." << endl;
            continue;
        }
        break;
    }
    updatedSession.id = updatedId;

    if (!readSessionText("Enter subject: ", updatedSession.subject,
                         sizeof(updatedSession.subject))) {
        return false;
    }
    if (teacherId == 0 &&
        !getIntegerInput("Enter teacher ID: ", 1, INT_MAX,
                         updatedSession.teacherId)) {
        return false;
    }
    if (!getIntegerInput("Enter room ID: ", 1, INT_MAX, updatedSession.roomId) ||
        !getIntegerInput("Enter student group ID: ", 1, INT_MAX,
                         updatedSession.studentGroupId) ||
        !readSessionWeekday(updatedSession.weekday)) {
        return false;
    }

    if (!readSessionTime("Enter start time (HH:MM): ", updatedSession.startTime,
                         0, true)) {
        return false;
    }

    int startMinutes;
    parseSessionTime(updatedSession.startTime, startMinutes);
    if (!readSessionTime("Enter end time (HH:MM): ", updatedSession.endTime,
                         startMinutes, false)) {
        return false;
    }

    if (!validateClassSchedule(sessions, count, updatedSession, sessionIndex)) {
        return true;
    }

    ClassSession originalSession = sessions[sessionIndex];
    sessions[sessionIndex] = updatedSession;
    if (saveSessions(sessions, count)) {
        if (updatedSession.id != originalSession.id &&
            !updateClassStatusIds(originalSession.id, updatedSession.id)) {
            sessions[sessionIndex] = originalSession;
            if (!saveSessions(sessions, count)) {
                cout << "Error: could not restore the original class." << endl;
            }
            return true;
        }
        cout << "Class updated." << endl;
    } else {
        sessions[sessionIndex] = originalSession;
    }

    return true;
}

bool readMondayDate(char mondayDate[11]) {
    string input;
    while (true) {
        cout << "Enter the Monday date for the week (YYYY-MM-DD): ";
        if (!getline(cin, input)) {
            return false;
        }

        int weekday;
        if (!parseGregorianDate(input.c_str(), weekday) || weekday != 1) {
            cout << "Enter a valid Monday date in YYYY-MM-DD format." << endl;
            continue;
        }

        for (int i = 0; i < 10; i++) {
            mondayDate[i] = input[i];
        }
        mondayDate[10] = '\0';
        return true;
    }
}

void showWeeklyTimetable(int teacherId) {
    ClassSession sessions[MAX_SESSIONS];
    int count = 0;
    if (!loadSessions(sessions, count)) {
        return;
    }

    int filterMode = teacherId == 0 ? 0 : 1;
    int filterId = teacherId;
    if (teacherId == 0) {
        int filterChoice;
        cout << "\nWeekly Timetable View" << endl;
        cout << "1. All classes" << endl;
        cout << "2. One teacher" << endl;
        cout << "3. One room" << endl;
        cout << "4. One student group" << endl;
        cout << "5. Back" << endl;
        cout << "6. Logout" << endl;
        if (!getMenuChoice(1, 6, filterChoice) || filterChoice == 5) {
            return;
        }
        if (filterChoice == 6) {
            logoutRequested = true;
            return;
        }

        filterMode = filterChoice - 1;
        if (filterMode != 0) {
            const char *prompt = "Enter ID: ";
            if (filterMode == 1) {
                prompt = "Enter teacher ID: ";
            } else if (filterMode == 2) {
                prompt = "Enter room ID: ";
            } else {
                prompt = "Enter student group ID: ";
            }
            if (!getIntegerInput(prompt, 1, INT_MAX, filterId)) {
                return;
            }
        }
    }

    char mondayDate[11];
    if (!readMondayDate(mondayDate)) {
        return;
    }

    ClassStatus classStatuses[MAX_CLASS_STATUSES];
    int classStatusCount = 0;
    if (!loadClassStatuses(classStatuses, classStatusCount)) {
        return;
    }

    cout << "\nWeekly Timetable";
    if (filterMode == 1) {
        cout << " - Teacher ID: " << filterId;
    } else if (filterMode == 2) {
        cout << " - Room ID: " << filterId;
    } else if (filterMode == 3) {
        cout << " - Student Group ID: " << filterId;
    }
    cout << endl;

    for (int weekday = 0; weekday < 5; weekday++) {
        char date[11];
        if (!addDaysToDate(mondayDate, weekday, date)) {
            cout << "Error: could not calculate the date for "
                 << WEEKDAY_NAMES[weekday] << "." << endl;
            return;
        }

        char holidayName[100];
        bool isHoliday;
        if (!lookupHoliday(date, holidayName, sizeof(holidayName), isHoliday)) {
            return;
        }

        cout << "\n" << WEEKDAY_NAMES[weekday] << " (" << date << "): ";
        if (isHoliday) {
            cout << "Holiday: " << holidayName << ", no class" << endl;
            continue;
        }
        cout << endl;

        int classIndexes[MAX_SESSIONS];
        int dayClassCount = 0;
        for (int i = 0; i < count; i++) {
            bool matchesFilter =
                filterMode == 0 ||
                (filterMode == 1 && sessions[i].teacherId == filterId) ||
                (filterMode == 2 && sessions[i].roomId == filterId) ||
                (filterMode == 3 && sessions[i].studentGroupId == filterId);
            if (sessions[i].weekday == weekday && matchesFilter) {
                classIndexes[dayClassCount] = i;
                dayClassCount++;
            }
        }

        for (int i = 1; i < dayClassCount; i++) {
            int currentIndex = classIndexes[i];
            int currentStart;
            int currentEnd;
            parseSessionTime(sessions[currentIndex].startTime, currentStart);
            parseSessionTime(sessions[currentIndex].endTime, currentEnd);
            int position = i;

            while (position > 0) {
                int previousIndex = classIndexes[position - 1];
                int previousStart;
                int previousEnd;
                parseSessionTime(sessions[previousIndex].startTime, previousStart);
                parseSessionTime(sessions[previousIndex].endTime, previousEnd);

                bool previousComesAfter =
                    previousStart > currentStart ||
                    (previousStart == currentStart && previousEnd > currentEnd) ||
                    (previousStart == currentStart && previousEnd == currentEnd &&
                     sessions[previousIndex].id > sessions[currentIndex].id);
                if (!previousComesAfter) {
                    break;
                }

                classIndexes[position] = previousIndex;
                position--;
            }
            classIndexes[position] = currentIndex;
        }

        if (dayClassCount == 0) {
            cout << "  No classes scheduled." << endl;
            continue;
        }

        for (int i = 0; i < dayClassCount; i++) {
            const ClassSession &session = sessions[classIndexes[i]];
            int statusIndex = findClassStatus(classStatuses, classStatusCount,
                                              session.id, date);
            const char *status = statusIndex == -1
                                     ? "Scheduled"
                                     : classStatuses[statusIndex].status;
            cout << "  " << session.startTime << "-" << session.endTime
                 << " | " << session.subject
                 << " | Teacher ID: " << session.teacherId
                 << " | Room ID: " << session.roomId
                 << " | Group ID: " << session.studentGroupId
                 << " | Status: " << status << endl;
        }
    }
}

bool readClassOccurrenceDate(const ClassSession &session, char date[11],
                             bool &classOccurs) {
    string input;
    while (true) {
        cout << "Enter the class date for that week (YYYY-MM-DD): ";
        if (!getline(cin, input)) {
            return false;
        }

        int weekday;
        if (!parseGregorianDate(input.c_str(), weekday)) {
            cout << "Enter a valid Gregorian date in YYYY-MM-DD format." << endl;
            continue;
        }
        if (weekday != session.weekday + 1) {
            cout << "Choose a " << WEEKDAY_NAMES[session.weekday]
                 << " date for this class." << endl;
            continue;
        }

        char holidayName[100];
        bool isHoliday;
        if (!lookupHoliday(input.c_str(), holidayName, sizeof(holidayName),
                           isHoliday)) {
            return false;
        }
        if (isHoliday) {
            cout << "This date is a holiday. There is no class to confirm or cancel."
                 << endl;
            classOccurs = false;
            return true;
        }

        for (int i = 0; i < 10; i++) {
            date[i] = input[i];
        }
        date[10] = '\0';
        classOccurs = true;
        return true;
    }
}

bool updateOwnClassStatus(int teacherId, const char *status) {
    if (strcmp(status, "Confirmed") != 0 &&
        strcmp(status, "Cancelled") != 0) {
        cout << "Error: invalid class status." << endl;
        return true;
    }

    ClassSession sessions[MAX_SESSIONS];
    int count = 0;
    if (!loadSessions(sessions, count)) {
        return true;
    }

    int classId;
    if (!getIntegerInput("Enter the ID of your class: ", 1, INT_MAX, classId)) {
        return false;
    }
    int sessionIndex = findSessionById(sessions, count, classId);
    if (sessionIndex == -1 || sessions[sessionIndex].teacherId != teacherId) {
        cout << "Class not found in your timetable." << endl;
        return true;
    }

    char date[11];
    bool classOccurs;
    if (!readClassOccurrenceDate(sessions[sessionIndex], date, classOccurs)) {
        return false;
    }
    if (!classOccurs) {
        return true;
    }

    if (setClassStatus(classId, date, status)) {
        cout << "Class " << status << " for " << date
             << " only. Other weeks remain scheduled." << endl;
    }
    return true;
}

bool suggestionRanksBefore(const RescheduleSuggestion &first,
                           const RescheduleSuggestion &second,
                           int currentWeekday, int currentStart) {
    int firstDifferentDay = first.weekday == currentWeekday ? 0 : 1;
    int secondDifferentDay = second.weekday == currentWeekday ? 0 : 1;
    if (firstDifferentDay != secondDifferentDay) {
        return firstDifferentDay < secondDifferentDay;
    }

    int firstDistance = first.startMinutes - currentStart;
    if (firstDistance < 0) {
        firstDistance = -firstDistance;
    }
    int secondDistance = second.startMinutes - currentStart;
    if (secondDistance < 0) {
        secondDistance = -secondDistance;
    }
    if (firstDistance != secondDistance) {
        return firstDistance < secondDistance;
    }
    if (first.weekday != second.weekday) {
        return first.weekday < second.weekday;
    }
    return first.roomId < second.roomId;
}

bool suggestRecurringReschedule(ClassSession sessions[], int count,
                                int sessionIndex) {
    ClassSession originalSession = sessions[sessionIndex];
    int currentStart;
    int currentEnd;
    if (!parseSessionTime(originalSession.startTime, currentStart) ||
        !parseSessionTime(originalSession.endTime, currentEnd)) {
        cout << "Error: the class has an invalid time." << endl;
        return true;
    }
    int duration = currentEnd - currentStart;

    char mondayDate[11];
    if (!readMondayDate(mondayDate)) {
        return false;
    }

    int groupSize;
    bool groupExists;
    if (!getGroupSize(originalSession.studentGroupId, groupSize, groupExists)) {
        return true;
    }
    if (!groupExists) {
        cout << "Student group ID " << originalSession.studentGroupId
             << " does not exist." << endl;
        return true;
    }

    Room rooms[MAX_ROOMS];
    int roomCount = 0;
    if (!getRoomList(rooms, roomCount)) {
        return true;
    }

    bool availableWeekdays[5];
    char dates[5][11];
    for (int weekday = 0; weekday < 5; weekday++) {
        if (!addDaysToDate(mondayDate, weekday, dates[weekday])) {
            cout << "Error: could not calculate the date for "
                 << WEEKDAY_NAMES[weekday] << "." << endl;
            return true;
        }
        char holidayName[100];
        bool isHoliday;
        if (!lookupHoliday(dates[weekday], holidayName, sizeof(holidayName),
                           isHoliday)) {
            return true;
        }
        availableWeekdays[weekday] = !isHoliday;
    }

    RescheduleSuggestion bestSuggestions[5];
    int bestCount = 0;

    // NEW (30-minute reschedule search): rank valid weekday, time and room combinations.
    for (int weekday = 0; weekday < 5; weekday++) {
        if (!availableWeekdays[weekday]) {
            continue;
        }
        for (int start = FIRST_CLASS_MINUTE; start < LAST_CLASS_MINUTE;
             start += 30) {
            int end = start + duration;
            if (end > LAST_CLASS_MINUTE) {
                continue;
            }

            for (int roomIndex = 0; roomIndex < roomCount; roomIndex++) {
                if (rooms[roomIndex].capacity < groupSize) {
                    continue;
                }
                if (weekday == originalSession.weekday &&
                    start == currentStart &&
                    rooms[roomIndex].id == originalSession.roomId) {
                    continue;
                }

                ClassSession candidate = originalSession;
                candidate.weekday = weekday;
                candidate.roomId = rooms[roomIndex].id;
                formatSessionTime(start, candidate.startTime);
                formatSessionTime(end, candidate.endTime);
                if (hasClassConflicts(sessions, count, candidate, sessionIndex,
                                      false)) {
                    continue;
                }

                RescheduleSuggestion suggestion;
                suggestion.weekday = weekday;
                suggestion.startMinutes = start;
                suggestion.endMinutes = end;
                suggestion.roomId = rooms[roomIndex].id;

                int insertionIndex = 0;
                while (insertionIndex < bestCount &&
                       !suggestionRanksBefore(suggestion,
                                              bestSuggestions[insertionIndex],
                                              originalSession.weekday,
                                              currentStart)) {
                    insertionIndex++;
                }
                if (insertionIndex >= 5) {
                    continue;
                }

                int newCount = bestCount < 5 ? bestCount + 1 : bestCount;
                for (int i = newCount - 1; i > insertionIndex; i--) {
                    bestSuggestions[i] = bestSuggestions[i - 1];
                }
                bestSuggestions[insertionIndex] = suggestion;
                bestCount = newCount;
            }
        }
    }

    if (bestCount == 0) {
        cout << "No free reschedule suggestions are available for that week."
             << endl;
        return true;
    }

    cout << "\nBest free weekly reschedule options" << endl;
    for (int i = 0; i < bestCount; i++) {
        const RescheduleSuggestion &suggestion = bestSuggestions[i];
        char startTime[6];
        char endTime[6];
        formatSessionTime(suggestion.startMinutes, startTime);
        formatSessionTime(suggestion.endMinutes, endTime);
        cout << (i + 1) << ". " << WEEKDAY_NAMES[suggestion.weekday]
             << " (" << dates[suggestion.weekday] << "), "
             << startTime << "-" << endTime
             << ", room ID " << suggestion.roomId << endl;
    }
    cout << (bestCount + 1) << ". Back" << endl;
    cout << (bestCount + 2) << ". Logout" << endl;

    int choice;
    if (!getMenuChoice(1, bestCount + 2, choice)) {
        return false;
    }
    if (choice == bestCount + 1) {
        return true;
    }
    if (choice == bestCount + 2) {
        logoutRequested = true;
        return true;
    }

    const RescheduleSuggestion &selected = bestSuggestions[choice - 1];
    ClassSession updatedSession = originalSession;
    updatedSession.weekday = selected.weekday;
    updatedSession.roomId = selected.roomId;
    formatSessionTime(selected.startMinutes, updatedSession.startTime);
    formatSessionTime(selected.endMinutes, updatedSession.endTime);

    if (!validateClassSchedule(sessions, count, updatedSession, sessionIndex)) {
        cout << "The selected option is no longer available; nothing was saved."
             << endl;
        return true;
    }

    sessions[sessionIndex] = updatedSession;
    if (saveSessions(sessions, count)) {
        cout << "Class rescheduled weekly." << endl;
    } else {
        sessions[sessionIndex] = originalSession;
    }
    return true;
}

bool rescheduleSession(ClassSession sessions[], int count, int teacherId) {
    int id;
    if (!getIntegerInput("Enter the ID of the class to reschedule: ",
                         1, INT_MAX, id)) {
        return false;
    }

    int sessionIndex = findSessionById(sessions, count, id);
    if (sessionIndex == -1) {
        cout << "Class not found." << endl;
        return true;
    }
    if (teacherId != 0 && sessions[sessionIndex].teacherId != teacherId) {
        cout << "You can only reschedule your own classes." << endl;
        return true;
    }
    if (teacherId != 0) {
        return suggestRecurringReschedule(sessions, count, sessionIndex);
    }

    char mondayDate[11];
    if (!readMondayDate(mondayDate)) {
        return false;
    }

    bool availableDays[5];
    char dates[5][11];
    for (int weekday = 0; weekday < 5; weekday++) {
        if (!addDaysToDate(mondayDate, weekday, dates[weekday])) {
            cout << "Error: could not calculate the date for "
                 << WEEKDAY_NAMES[weekday] << "." << endl;
            return true;
        }

        char holidayName[100];
        bool isHoliday;
        if (!lookupHoliday(dates[weekday], holidayName, sizeof(holidayName),
                           isHoliday)) {
            return true;
        }
        availableDays[weekday] = !isHoliday;
        if (availableDays[weekday]) {
            cout << (weekday + 1) << ". " << WEEKDAY_NAMES[weekday]
                 << " (" << dates[weekday] << ")" << endl;
        }
    }

    bool anyAvailable = false;
    for (int weekday = 0; weekday < 5; weekday++) {
        if (availableDays[weekday]) {
            anyAvailable = true;
        }
    }
    if (!anyAvailable) {
        cout << "No weekdays are available in that week because each is a holiday."
             << endl;
        return true;
    }

    int choice;
    while (true) {
        if (!getIntegerInput("Choose an available weekday: ", 1, 5, choice)) {
            return false;
        }
        if (availableDays[choice - 1]) {
            break;
        }
        cout << "That weekday is a holiday and cannot be selected." << endl;
    }

    ClassSession updatedSession = sessions[sessionIndex];
    updatedSession.weekday = choice - 1;
    if (!validateClassSchedule(sessions, count, updatedSession, sessionIndex)) {
        return true;
    }

    ClassSession originalSession = sessions[sessionIndex];
    sessions[sessionIndex] = updatedSession;
    if (saveSessions(sessions, count)) {
        cout << "Class rescheduled for that weekday every week." << endl;
    } else {
        sessions[sessionIndex] = originalSession;
    }
    return true;
}

bool deleteSession(ClassSession sessions[], int &count, int teacherId) {
    int id;
    if (!getIntegerInput("Enter the ID of the class to delete: ", 1, INT_MAX, id)) {
        return false;
    }

    int sessionIndex = findSessionById(sessions, count, id);
    if (sessionIndex == -1) {
        cout << "Class not found." << endl;
        return true;
    }
    if (teacherId != 0 && sessions[sessionIndex].teacherId != teacherId) {
        cout << "You can only delete your own classes." << endl;
        return true;
    }

    ClassSession deletedSession = sessions[sessionIndex];
    for (int i = sessionIndex; i < count - 1; i++) {
        sessions[i] = sessions[i + 1];
    }

    if (saveSessions(sessions, count - 1)) {
        if (!deleteClassStatuses(id)) {
            for (int i = count - 1; i > sessionIndex; i--) {
                sessions[i] = sessions[i - 1];
            }
            sessions[sessionIndex] = deletedSession;
            if (!saveSessions(sessions, count)) {
                cout << "Error: could not restore the original class." << endl;
            }
            return true;
        }
        count--;
        cout << "Class deleted." << endl;
    } else {
        for (int i = count - 1; i > sessionIndex; i--) {
            sessions[i] = sessions[i - 1];
        }
        sessions[sessionIndex] = deletedSession;
    }

    return true;
}

bool checkSessionReference(int id, int referenceType, bool &used) {
    ClassSession sessions[MAX_SESSIONS];
    int count = 0;
    if (!loadSessions(sessions, count)) {
        return false;
    }

    used = false;
    for (int i = 0; i < count; i++) {
        if ((referenceType == 1 && sessions[i].teacherId == id) ||
            (referenceType == 2 && sessions[i].roomId == id) ||
            (referenceType == 3 && sessions[i].studentGroupId == id)) {
            used = true;
            break;
        }
    }

    return true;
}

bool isTeacherUsedInClass(int teacherId, bool &used) {
    return checkSessionReference(teacherId, 1, used);
}

bool isRoomUsedInClass(int roomId, bool &used) {
    return checkSessionReference(roomId, 2, used);
}

bool isGroupUsedInClass(int groupId, bool &used) {
    return checkSessionReference(groupId, 3, used);
}

bool manageSessions(int teacherId) {
    ClassSession sessions[MAX_SESSIONS];
    int count = 0;

    // NEW (text-file storage): loading and saving keeps classes available between runs.
    if (!loadSessions(sessions, count)) {
        return true;
    }

    int choice;
    while (true) {
        cout << "\nClass Management" << endl;
        cout << "1. Add class" << endl;
        cout << "2. View classes" << endl;
        cout << "3. Edit class" << endl;
        cout << "4. Delete class" << endl;
        cout << "5. Reschedule class" << endl;
        cout << "6. Weekly timetable" << endl;
        cout << "7. Back" << endl;
        cout << "8. Logout" << endl;

        if (!getMenuChoice(1, 8, choice)) {
            return false;
        }

        if (choice == 1) {
            if (!beginChange("Add class") ||
                !completeChange(addSession(sessions, count, teacherId))) {
                return false;
            }
        } else if (choice == 2) {
            viewSessions(sessions, count, teacherId);
        } else if (choice == 3) {
            if (!beginChange("Edit class") ||
                !completeChange(editSession(sessions, count, teacherId))) {
                return false;
            }
        } else if (choice == 4) {
            if (!beginChange("Delete class") ||
                !completeChange(deleteSession(sessions, count, teacherId))) {
                return false;
            }
        } else if (choice == 5) {
            if (!beginChange("Reschedule class") ||
                !completeChange(rescheduleSession(sessions, count, teacherId))) {
                return false;
            }
        } else if (choice == 6) {
            showWeeklyTimetable(teacherId);
            if (logoutRequested) {
                return true;
            }
        } else if (choice == 7) {
            return true;
        } else {
            logoutRequested = true;
            return true;
        }
    }
}
