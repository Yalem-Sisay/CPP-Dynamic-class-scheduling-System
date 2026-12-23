#ifndef ROOM_H
#define ROOM_H

#include "models.h"

const int MAX_ROOMS = 100;

bool manageRooms();
bool roomIdExists(int id, bool &exists);
bool getRoomCapacity(int id, int &capacity, bool &exists);
bool getRoomList(Room rooms[], int &count);

#endif
