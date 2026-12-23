#include <iostream>
#include <cstring>

#include "change_log.h"
#include "group.h"
#include "holiday.h"
#include "room.h"
#include "reports.h"
#include "session.h"
#include "teacher_data.h"
#include "utils.h"
#include "users.h"

using namespace std;

bool showAdministratorMenu()
{
    int choice;

    while (true)
    {
        cout << "\nAdministrator Menu" << endl;
        cout << "1. Manage teachers" << endl;
        cout << "2. Manage rooms" << endl;
        cout << "3. Manage student groups" << endl;
        cout << "4. Manage class sessions" << endl;
        cout << "5. Manage holidays" << endl;
        cout << "6. Create teacher account" << endl;
        cout << "7. Undo last change" << endl;
        cout << "8. View change log" << endl;
        cout << "9. Reports" << endl;
        cout << "10. Logout" << endl;

        if (!getMenuChoice(1, 10, choice))
        {
            return false;
        }

        if (choice == 10)
        {
            logoutRequested = true;
            return true;
        }

        if (choice == 1)
        {
            if (!manageTeachers())
            {
                return false;
            }
            if (logoutRequested)
            {
                return true;
            }
        }
        else if (choice == 2)
        {
            if (!manageRooms())
            {
                return false;
            }
            if (logoutRequested)
            {
                return true;
            }
        }
        else if (choice == 3)
        {
            if (!manageGroups())
            {
                return false;
            }
            if (logoutRequested)
            {
                return true;
            }
        }
        else if (choice == 4)
        {
            if (!manageSessions())
            {
                return false;
            }
            if (logoutRequested)
            {
                return true;
            }
        }
        else if (choice == 5)
        {
            if (!manageHolidays())
            {
                return false;
            }
            if (logoutRequested)
            {
                return true;
            }
        }
        else if (choice == 6)
        {
            if (!beginChange("Create teacher account") ||
                !completeChange(createTeacherAccount()))
            {
                return false;
            }
        }
        else if (choice == 7)
        {
            if (!undoLastChange())
            {
                return false;
            }
        }
        else if (choice == 8)
        {
            viewChangeLog();
        }
        else if (choice == 9)
        {
            if (!showReports())
            {
                return false;
            }
        }
        else
        {
            cout << "Coming soon" << endl;
        }
    }
}

bool showTeacherMenu(int teacherId)
{
    int choice;

    while (true)
    {
        cout << "\nTeacher Menu" << endl;
        cout << "1. View my timetable" << endl;
        cout << "2. Manage my classes" << endl;
        cout << "3. Confirm my class for one week" << endl;
        cout << "4. Cancel my class for one week" << endl;
        cout << "5. Logout" << endl;

        if (!getMenuChoice(1, 5, choice))
        {
            return false;
        }

        if (choice == 5)
        {
            logoutRequested = true;
            return true;
        }

        if (choice == 1)
        {
            showWeeklyTimetable(teacherId);
        }
        else if (choice == 2)
        {
            if (!manageSessions(teacherId))
            {
                return false;
            }
        }
        else if (choice == 3)
        {
            if (!beginChange("Confirm class occurrence") ||
                !completeChange(updateOwnClassStatus(teacherId, "Confirmed")))
            {
                return false;
            }
        }
        else if (choice == 4)
        {
            if (!beginChange("Cancel class occurrence") ||
                !completeChange(updateOwnClassStatus(teacherId, "Cancelled")))
            {
                return false;
            }
        }
        if (logoutRequested)
        {
            return true;
        }
    }
}

int main()
{
    int choice;

    cout << "Dynamic Lecture Hall and Timetable Scheduling System" << endl;
    if (!ensureFirstAdministrator())
    {
        return 1;
    }

    while (true)
    {
        cout << "\nStart Screen" << endl;
        cout << "1. Login" << endl;
        cout << "2. Exit" << endl;

        if (!getMenuChoice(1, 2, choice))
        {
            break;
        }

        if (choice == 1)
        {
            User loggedInUser;
            if (!loginUser(loggedInUser))
            {
                continue;
            }

            logoutRequested = false;
            bool menuCompleted;
            if (strcmp(loggedInUser.role, "Administrator") == 0)
            {
                menuCompleted = showAdministratorMenu();
            }
            else
            {
                menuCompleted = showTeacherMenu(loggedInUser.teacherId);
            }

            if (!menuCompleted)
            {
                break;
            }
            if (logoutRequested)
            {
                logoutRequested = false;
                cout << "Logged out." << endl;
            }
        }
        else
        {
            cout << "Exiting program." << endl;
            break;
        }
    }

    return 0;
}
