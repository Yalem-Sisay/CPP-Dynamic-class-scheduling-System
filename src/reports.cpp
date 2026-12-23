#include <cstring>
#include <iostream>

#include "models.h"
#include "reports.h"
#include "room.h"
#include "session.h"
#include "teacher_data.h"
#include "utils.h"

using namespace std;

// NEW (weekly report totals): reports summarize recurring sessions and recorded
// cancellations using the existing fixed-size data arrays.
bool parseReportTime(const char value[6], int &minutes) {
    if (value[2] != ':' ||
        value[0] < '0' || value[0] > '9' ||
        value[1] < '0' || value[1] > '9' ||
        value[3] < '0' || value[3] > '9' ||
        value[4] < '0' || value[4] > '9') {
        return false;
    }

    int hours = (value[0] - '0') * 10 + (value[1] - '0');
    int minutePart = (value[3] - '0') * 10 + (value[4] - '0');
    if (hours > 23 || minutePart > 59) {
        return false;
    }

    minutes = hours * 60 + minutePart;
    return true;
}

bool getSessionDuration(const ClassSession &session, int &duration) {
    int start;
    int end;
    if (!parseReportTime(session.startTime, start) ||
        !parseReportTime(session.endTime, end) || end <= start) {
        cout << "Error: invalid time in class ID " << session.id << "." << endl;
        return false;
    }
    duration = end - start;
    return true;
}

void printHoursMinutes(int minutes) {
    cout << minutes / 60 << " h " << minutes % 60 << " min";
}

int findRoomIndex(const Room rooms[], int count, int roomId) {
    for (int i = 0; i < count; i++) {
        if (rooms[i].id == roomId) {
            return i;
        }
    }
    return -1;
}

int findTeacherIndex(const Teacher teachers[], int count, int teacherId) {
    for (int i = 0; i < count; i++) {
        if (teachers[i].id == teacherId) {
            return i;
        }
    }
    return -1;
}

int findClassIndex(const ClassSession sessions[], int count, int classId) {
    for (int i = 0; i < count; i++) {
        if (sessions[i].id == classId) {
            return i;
        }
    }
    return -1;
}

void showRoomUseReport() {
    Room rooms[MAX_ROOMS];
    int roomCount = 0;
    ClassSession sessions[MAX_SESSIONS];
    int sessionCount = 0;
    if (!getRoomList(rooms, roomCount) ||
        !getClassList(sessions, sessionCount)) {
        return;
    }

    for (int i = 0; i < sessionCount; i++) {
        if (findRoomIndex(rooms, roomCount, sessions[i].roomId) == -1) {
            cout << "Error: class ID " << sessions[i].id
                 << " refers to missing room ID " << sessions[i].roomId << "."
                 << endl;
            return;
        }
    }

    cout << "\nWeekly Room Use (recurring schedule)" << endl;
    cout << "One room has 45 weekday teaching hours available; "
         << "holidays and one-week cancellations are not deducted." << endl;
    if (roomCount == 0) {
        cout << "No rooms have been added." << endl;
        return;
    }

    const int WEEKLY_AVAILABLE_MINUTES = 45 * 60;
    for (int roomIndex = 0; roomIndex < roomCount; roomIndex++) {
        int totalMinutes = 0;
        int classCount = 0;
        for (int i = 0; i < sessionCount; i++) {
            if (sessions[i].roomId != rooms[roomIndex].id) {
                continue;
            }
            int duration;
            if (!getSessionDuration(sessions[i], duration)) {
                return;
            }
            totalMinutes += duration;
            classCount++;
        }

        int percentageHundredths =
            (totalMinutes * 10000) / WEEKLY_AVAILABLE_MINUTES;
        cout << "Room ID: " << rooms[roomIndex].id
             << " | Name: " << rooms[roomIndex].name
             << " | Capacity: " << rooms[roomIndex].capacity
             << " | Classes per week: " << classCount
             << " | Scheduled use: ";
        printHoursMinutes(totalMinutes);
        cout << " per week | Time use: " << percentageHundredths / 100 << ".";
        if (percentageHundredths % 100 < 10) {
            cout << "0";
        }
        cout << percentageHundredths % 100 << "%" << endl;
    }
}

void showTeacherHoursReport() {
    Teacher teachers[MAX_TEACHERS];
    int teacherCount = 0;
    ClassSession sessions[MAX_SESSIONS];
    int sessionCount = 0;
    if (!getTeacherList(teachers, teacherCount) ||
        !getClassList(sessions, sessionCount)) {
        return;
    }

    for (int i = 0; i < sessionCount; i++) {
        if (findTeacherIndex(teachers, teacherCount, sessions[i].teacherId) == -1) {
            cout << "Error: class ID " << sessions[i].id
                 << " refers to missing teacher ID " << sessions[i].teacherId
                 << "." << endl;
            return;
        }
    }

    cout << "\nWeekly Teacher Hours (recurring schedule)" << endl;
    cout << "Holidays and one-week cancellations are not deducted." << endl;
    if (teacherCount == 0) {
        cout << "No teachers have been added." << endl;
        return;
    }

    for (int teacherIndex = 0; teacherIndex < teacherCount; teacherIndex++) {
        int totalMinutes = 0;
        int classCount = 0;
        for (int i = 0; i < sessionCount; i++) {
            if (sessions[i].teacherId != teachers[teacherIndex].id) {
                continue;
            }
            int duration;
            if (!getSessionDuration(sessions[i], duration)) {
                return;
            }
            totalMinutes += duration;
            classCount++;
        }

        cout << "Teacher ID: " << teachers[teacherIndex].id
             << " | Name: " << teachers[teacherIndex].name
             << " | Classes per week: " << classCount
             << " | Teaching hours per week: ";
        printHoursMinutes(totalMinutes);
        cout << endl;
    }
}

void showCancelledClassesReport() {
    ClassStatus statuses[MAX_CLASS_STATUSES];
    int statusCount = 0;
    ClassSession sessions[MAX_SESSIONS];
    int sessionCount = 0;
    Teacher teachers[MAX_TEACHERS];
    int teacherCount = 0;
    if (!getClassStatusList(statuses, statusCount) ||
        !getClassList(sessions, sessionCount) ||
        !getTeacherList(teachers, teacherCount)) {
        return;
    }

    cout << "\nCancelled Class Occurrences" << endl;
    int cancelledCount = 0;
    for (int i = 0; i < statusCount; i++) {
        if (strcmp(statuses[i].status, "Cancelled") != 0) {
            continue;
        }

        int sessionIndex = findClassIndex(sessions, sessionCount,
                                          statuses[i].classId);
        if (sessionIndex == -1) {
            cout << "Error: cancellation for class ID " << statuses[i].classId
                 << " has no matching class." << endl;
            continue;
        }

        const ClassSession &session = sessions[sessionIndex];
        int teacherIndex = findTeacherIndex(teachers, teacherCount,
                                            session.teacherId);
        cout << statuses[i].date << " | Class ID: " << session.id
             << " | Subject: " << session.subject
             << " | Teacher: ";
        if (teacherIndex == -1) {
            cout << "ID " << session.teacherId;
        } else {
            cout << teachers[teacherIndex].name << " (ID "
                 << session.teacherId << ")";
        }
        cout << " | Room ID: " << session.roomId
             << " | Group ID: " << session.studentGroupId << endl;
        cancelledCount++;
    }

    if (cancelledCount == 0) {
        cout << "No cancelled class occurrences found." << endl;
    }
}

bool showReports() {
    int choice;
    while (true) {
        cout << "\nReports" << endl;
        cout << "1. Room use" << endl;
        cout << "2. Teacher hours" << endl;
        cout << "3. Cancelled classes" << endl;
        cout << "4. Back" << endl;
        if (!getMenuChoice(1, 4, choice)) {
            return false;
        }

        if (choice == 1) {
            showRoomUseReport();
        } else if (choice == 2) {
            showTeacherHoursReport();
        } else if (choice == 3) {
            showCancelledClassesReport();
        } else {
            return true;
        }
    }
}
