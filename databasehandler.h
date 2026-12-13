#ifndef DATABASEHANDLER_H
#define DATABASEHANDLER_H

#include "email.h"
#include <QList>
#include <QDate>
#include <QMap>
#include <QSqlDatabase>

class DatabaseHandler {
public:
    DatabaseHandler();

    // This fetches X amount of emails.
    QList<Email> loadEmails(int limit, const QDate &date = QDate(), bool *loaded = nullptr);
    //counts visible calendar emails by date
    bool loadCalendarDates(QMap<QDate, int> &dates);
    //loads drafts
    bool loadDrafts(QList<Draft> &drafts);
    //insert a new draft, or updates an exisitng draft
    bool saveDraft(const Draft &draft);
    //delete a draft <which the user selected>
    bool deleteDraft(int id);
    //hide a message from one users mail list and calendar
    bool deleteEmail(int id);
};

#endif // DATABASEHANDLER_H
