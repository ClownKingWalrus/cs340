#ifndef EMAIL_H
#define EMAIL_H

#include <QString>
#include <QList>
#include <QDate>

struct Recipient {
    int id;
    QString username;
};

struct Email {
    int messageId;
    int senderId;
    QString senderUsername;
    QString subject;
    QString body;
    QList<Recipient> recipients;
    QDate calendarDate;
};

struct Draft {
    int id = 0;
    QString recipient;
    QString subject;
    QString body;
    QDate date;
};

#endif // EMAIL_H
