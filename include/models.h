#ifndef MODELS_H
#define MODELS_H

struct Teacher {
    int id;
    char name[100];
    char department[100];
};

struct Room {
    int id;
    char name[100];
    int capacity;
};

struct StudentGroup {
    int id;
    char name[100];
    int studentCount;
};

struct ClassSession {
    int id;
    char subject[100];
    int teacherId;
    int roomId;
    int studentGroupId;
    int weekday;
    char startTime[6];
    char endTime[6];
};

struct ClassStatus {
    int classId;
    char date[11];
    char status[12];
};

struct Holiday {
    char date[11];
    char name[100];
};

struct User {
    int id;
    char username[50];
    char password[50];
    char role[20];
    int teacherId;
};

#endif
