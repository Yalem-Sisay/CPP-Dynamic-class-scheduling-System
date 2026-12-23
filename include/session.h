#ifndef SESSION_H
#define SESSION_H

#include "models.h"

const int MAX_SESSIONS = 100;
const int MAX_CLASS_STATUSES = 1000;

bool manageSessions(int teacherId = 0);
void showWeeklyTimetable(int teacherId = 0);
bool updateOwnClassStatus(int teacherId, const char *status);
bool getClassList(ClassSession sessions[], int &count);
bool getClassStatusList(ClassStatus statuses[], int &count);
bool isTeacherUsedInClass(int teacherId, bool &used);
bool isRoomUsedInClass(int roomId, bool &used);
bool isGroupUsedInClass(int groupId, bool &used);

#endif
