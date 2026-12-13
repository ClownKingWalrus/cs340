#include "databasehandler.h"
#include "HelperFile.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

//create a database helper that uses the shared connection
DatabaseHandler::DatabaseHandler() {}

//counts visible calendar emails by date
bool DatabaseHandler::loadCalendarDates(QMap<QDate, int> &dates)
{
    QSqlQuery query(Utils::GetConn());
    query.prepare(R"(
        SELECT m.calendar_date, COUNT(*)
        FROM public.messages m
        WHERE m.calendar_date IS NOT NULL AND (
            m.userid = ? OR EXISTS (
                SELECT 1 FROM public.messagesrecieved mr
                WHERE mr.messageid = m.messageid AND mr.receiverid = ?
            )
        )
        AND NOT EXISTS (
            SELECT 1 FROM public.deleted_emails d
            WHERE d.userid = ? AND d.messageid = m.messageid
        )
        GROUP BY m.calendar_date
    )");
    query.addBindValue(Utils::currentUserID);
    query.addBindValue(Utils::currentUserID);
    query.addBindValue(Utils::currentUserID);

    if (!query.exec()) {
        Utils::PrintSqlError(query.lastError());
        return false;
    }

    dates.clear();
    while (query.next()) {
        dates.insert(query.value(0).toDate(), query.value(1).toInt());
    }
    return true;
}

//loads drafts
bool DatabaseHandler::loadDrafts(QList<Draft> &drafts)
{
    QSqlQuery query(Utils::GetConn());
    query.prepare("SELECT draftid, recipient, subject, body, calendar_date "
                  "FROM public.email_drafts WHERE userid = ? ORDER BY draftid DESC");
    query.addBindValue(Utils::currentUserID);
    if (!query.exec()) {
        Utils::PrintSqlError(query.lastError());
        return false;
    }

    drafts.clear();
    while (query.next()) {
        drafts.append({query.value(0).toInt(), query.value(1).toString(),
                       query.value(2).toString(), query.value(3).toString(),
                       query.value(4).toDate()});
    }
    return true;
}

//insert a new draft, or updates an exisitng draft
bool DatabaseHandler::saveDraft(const Draft &draft)
{
    QSqlQuery query(Utils::GetConn());
    if (draft.id == 0) {
        query.prepare("INSERT INTO public.email_drafts (recipient, subject, body, calendar_date, userid) "
                      "VALUES (?, ?, ?, ?, ?)");
    } else {
        query.prepare("UPDATE public.email_drafts SET recipient = ?, subject = ?, body = ?, "
                      "calendar_date = ? WHERE userid = ? AND draftid = ?");
    }

    query.addBindValue(draft.recipient.isNull() ? QStringLiteral("") : draft.recipient);
    query.addBindValue(draft.subject.isNull() ? QStringLiteral("") : draft.subject);
    query.addBindValue(draft.body.isNull() ? QStringLiteral("") : draft.body);
    query.addBindValue(draft.date.isValid() ? QVariant(draft.date)
                                          : QVariant(QMetaType::fromType<QDate>()));
    query.addBindValue(Utils::currentUserID);
    if (draft.id != 0) {
        query.addBindValue(draft.id);
    }
    if (!query.exec()) {
        Utils::PrintSqlError(query.lastError());
        return false;
    }
    return query.numRowsAffected() == 1;
}

//delete a draft <which the user selected>
bool DatabaseHandler::deleteDraft(int id)
{
    QSqlQuery query(Utils::GetConn());
    query.prepare("DELETE FROM public.email_drafts WHERE userid = ? AND draftid = ?");
    query.addBindValue(Utils::currentUserID);
    query.addBindValue(id);
    return query.exec() && query.numRowsAffected() == 1;
}

//hide a message from one users mail list and calendar
bool DatabaseHandler::deleteEmail(int id)
{
    QSqlQuery query(Utils::GetConn());
    query.prepare(R"(
        INSERT INTO public.deleted_emails (userid, messageid)
        SELECT :user, m.messageid FROM public.messages m
        WHERE m.messageid = :message AND (
            m.userid = :sender OR EXISTS (
                SELECT 1 FROM public.messagesrecieved
                WHERE messageid = m.messageid AND receiverid = :receiver
            )
        )
        ON CONFLICT DO NOTHING
    )");
    query.bindValue(":user", Utils::currentUserID);
    query.bindValue(":message", id);
    query.bindValue(":sender", Utils::currentUserID);
    query.bindValue(":receiver", Utils::currentUserID);
    return query.exec() && query.numRowsAffected() == 1;
}

// Read visible mail with an optional date filter and row limit
QList<Email> DatabaseHandler::loadEmails(int limit, const QDate &date, bool *loaded) {
    QList<Email> emails;

    //create the query
    QSqlDatabase db = Utils::GetConn();
    QSqlQuery query(db);

    // loads all the users emails
    QString sql = R"(
        SELECT
            m.messageid,
            m.userid AS sender_id,
            sender.username AS sender_username,
            m.subject,
            m.message,
            m.calendar_date,
            STRING_AGG(rec.userid || ':' || rec.username, ',') AS recipients_data
            FROM messages m
            JOIN "User" sender ON m.userid = sender.userid
            LEFT JOIN messagesrecieved mr ON m.messageid = mr.messageid
            LEFT JOIN "User" rec ON mr.receiverid = rec.userid
            WHERE (
                m.userid = :sender OR EXISTS (
                    SELECT 1 FROM public.messagesrecieved
                    WHERE messageid = m.messageid AND receiverid = :receiver
                )
            )
            AND NOT EXISTS (
                SELECT 1 FROM public.deleted_emails d
                WHERE d.userid = :viewer AND d.messageid = m.messageid
            )
    )";
    if (date.isValid()) {
        sql += " AND m.calendar_date = :date";
    }
    sql += R"(
            GROUP BY m.messageid, m.userid, sender.username, m.subject, m.message, m.calendar_date
            ORDER BY m.messageid DESC
    )";
    if (limit > 0) {
        sql += " LIMIT :limit";
    }
    query.prepare(sql);
    query.bindValue(":sender", Utils::currentUserID);
    query.bindValue(":receiver", Utils::currentUserID);
    query.bindValue(":viewer", Utils::currentUserID);
    if (date.isValid()) {
        query.bindValue(":date", date);
    }

    // Note: STRING_AGG() puts all recipients with ID and name onto one row for each email
    // This means that if one person sends an email to ten others, the ten people will appear on one row rather than making ten separate rows

    // To add a limit to the amount of emails pulled, query.bindValue() binds the limit variable from this code into the SQL
    if (limit > 0) {
        query.bindValue(":limit", limit);
    }

    //Error capturing
    const bool success = query.exec();
    if (loaded) {
        *loaded = success;
    }
    if (!success) {
        qWarning() << "Database query failed: " << query.lastError().text();
        return emails;
    }

    //a while loop for each query value from the database
    while (query.next()) {
        //sets the object public variables equal to the query results
        Email email;
        email.messageId = query.value("messageid").toInt();
        email.senderId = query.value("sender_id").toInt();
        email.senderUsername = query.value("sender_username").toString();
        email.subject = query.value("subject").toString();
        email.body = query.value("message").toString();
        email.calendarDate = query.value("calendar_date").toDate();

        QString recipients = query.value("recipients_data").toString();
        if (!recipients.isEmpty()) {
            //recipientPairs gathers all the recipients and splits them with a comma for readability
            const QStringList recipientPairs = recipients.split(',');

            for (int i = 0; i < recipientPairs.size(); i++) {

                const QString &pair = recipientPairs[i];
                const QStringList parts = pair.split(':');

                if (parts.size() == 2) {
                    email.recipients.append({
                        parts[0].toInt(), parts[1]
                    });
                }
            }
        }

        //append the email
        emails.append(email);
    }


    return emails;
}
