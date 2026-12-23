#ifndef USERS_H
#define USERS_H

#include "models.h"

extern bool logoutRequested;

bool ensureFirstAdministrator();
bool loginUser(User &user);
bool createTeacherAccount();
bool deleteTeacherAccounts(int teacherId);
bool updateTeacherAccountLinks(int oldTeacherId, int newTeacherId);

#endif
