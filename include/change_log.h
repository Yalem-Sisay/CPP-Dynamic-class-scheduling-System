#ifndef CHANGE_LOG_H
#define CHANGE_LOG_H

void setChangeActor(const char *username);
bool beginChange(const char *action);
bool completeChange(bool operationSucceeded);
bool undoLastChange();
void viewChangeLog();

#endif
