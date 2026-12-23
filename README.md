# Dynamic Lecture Hall and Timetable Scheduling System

A procedural C++ timetable program that uses structs, fixed-size arrays, functions, and text files. It has no database or third-party library dependencies.

## Build and run

Open a terminal in the project folder and run:

```text
g++ -Iinclude src/*.cpp -o timetable
.\timetable.exe
```

Run the program from the project folder so its relative `data/` paths work. On first launch, it asks you to create the first Administrator account. Administrators create teacher accounts; there is no self-registration.

## Features

- Administrators manage teachers, rooms, student groups, classes, holidays, and teacher accounts.
- Class scheduling checks teacher, room, and student-group conflicts, room capacity, and the 08:00–17:00 weekday schedule.
- Weekly timetables can be viewed for all classes or filtered by teacher, room, or group.
- Teachers view and manage only their own classes. They can confirm or cancel a particular occurrence date and request suggested recurring reschedules.
- The Administrator's **Reports** menu provides:
  - **Room use:** recurring scheduled hours and percentage of 45 available weekday hours per room.
  - **Teacher hours:** recurring scheduled teaching hours per teacher.
  - **Cancelled classes:** recorded cancellation dates and matching class details.
- Room-use and teacher-hours reports describe the recurring timetable; they do not subtract holidays or one-week cancellations. The cancelled-classes report lists saved cancelled occurrences.
- Successful data changes are recorded with the signed-in username. Administrators can view the log and undo changes. Undo restores related data files together; undo actions are also logged. The fixed change-history limit is 10,000 changes.

## Data files

Application records are stored under `data/` as text files, including teachers, rooms, groups, classes, users, holidays, class statuses, and the change log. Undo snapshots are stored there as `undo_<number>.bin` files. Account passwords are plain text, so this is a local learning project, not a production authentication system.

## Manual test checklist

After building and launching:

1. Create the first Administrator, log in, add a room, group, and teacher, and create a class using their IDs.
2. Try duplicate IDs, edit each record type, and delete records. Deleting a teacher, room, or group used by a class should be blocked; deleting the class should allow those records to be deleted. Deleting a teacher should also remove their linked account.
3. Try a class outside 08:00–17:00, an undersized room, and overlapping teacher/room/group schedules; each should be rejected.
4. View the weekly timetable, including teacher, room, and group filters. Add and remove a holiday and check that it appears for that date.
5. Create a teacher account linked to the teacher record. Log in as that teacher, confirm or cancel one class date, and check that another week's occurrence remains Scheduled. Verify the teacher cannot access another teacher's class.
6. Reschedule the teacher's class and review the free-time suggestions.
7. As Administrator, open **Reports** and check room use, teacher hours, and cancelled occurrences against the records you entered.
8. View the change log, undo the last change, and verify that the affected data is restored.
