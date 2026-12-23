#ifndef TEACHER_DATA_H
#define TEACHER_DATA_H

#include "models.h"

const int MAX_TEACHERS = 100;

bool manageTeachers();
bool teacherIdExists(int id, bool &exists);
bool getTeacherList(Teacher teachers[], int &count);

#endif
