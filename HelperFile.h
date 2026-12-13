#pragma once

#include <iostream>
#include <fstream>
#include <string>

#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <qdatetime.h>
#include <QRandomGenerator>
#include <QVariant>

#include <QDebug>

#include "picosha2.h" //Sha256 hasher https://github.com/okdshin/PicoSHA2

//this assumes in order pgHostName, pgPort, pgDatabase, pgUser, pgPass
class Utils {
private:
    static inline const QString connectionName = "QPSQL";

public:
    inline static int currentUserID = -1;
    inline static std::string sessionID = "";
    //read the database settings and open the shared PostgreSQL connection
    static bool InitSql() {
        std::string pgHostName;
        std::string pgPort;
        std::string pgDatabase;
        std::string pgUser;
        std::string pgPass;

        std::ifstream file("../../.env"); //put your .env file in same dir as cpp and .h the ../ is required due to build file being being its own entity

        if (!file.is_open()) {
            std::cerr << "Error: Could not open the file!" << std::endl;
        }

        std::string line;
        int i = 0;

        //read line by line until the end of the file (apprently size_t is required cause npos is a massive number)
        while (std::getline(file, line)) {
            size_t pos = line.find('=');

            //npos just means not found or no match
            if (pos != std::string::npos) {
                //erase from index 0 up to (pos + 1) to include the '=' sign
                line.erase(0, pos + 1);
                if (i == 0) { pgHostName = line; }
                if (i == 1) { pgPort = line; }
                if (i == 2) { pgDatabase = line; }
                if (i == 3) { pgUser = line; }
                if (i == 4) { pgPass = line; }
                i++;
            }
        }

        file.close();

        if (i < 5) {
            qDebug() << "missing some postgres config check .env file!";
            return false;
        }

        //build the items to be returned
        QSqlDatabase db = QSqlDatabase::addDatabase("QPSQL", connectionName); //makes the connection name QPSQL

        db.setHostName(QString::fromStdString(pgHostName));
        db.setPort(std::stoi(pgPort));
        db.setDatabaseName(QString::fromStdString(pgDatabase));
        db.setUserName(QString::fromStdString(pgUser));
        db.setPassword(QString::fromStdString(pgPass));


        if (!db.open()) {
            qDebug() << "Connection failed:" << db.lastError().text();
            return false;
        }

        qDebug() << "Successfully connected to PostgreSQL!";
        return true;
    };

    // Return the shared PostgreSQL connection.
    static QSqlDatabase GetConn() {
        return QSqlDatabase::database(connectionName, false);
    }

    // Close and remove the shared PostgreSQL connection.
    static void Close() {
        if (!QSqlDatabase::contains(connectionName)) {
            return;
        }

        {
            QSqlDatabase db = QSqlDatabase::database(connectionName, false);
            db.close();
        }

        QSqlDatabase::removeDatabase(connectionName);

        qDebug() << "PostgreSQL connection closed!";
    }

    //create an account with a salted password hash
    static void CreateProfile(std::string UserName, std::string UserPassword, std::string Email) {

        try {
            //create the query
            QSqlDatabase db = Utils::GetConn();
            QSqlQuery query(db);

            std::srand(static_cast<unsigned int>(std::time(nullptr)));
            int min = 1000;
            int max = 999999999;
            int randomNumber = min + (std::rand() % (max - min + 1));

            std::string salt = UserName;
            salt += std::to_string(randomNumber);
            salt += UserPassword;
            salt = picosha2::hash256_hex_string(salt);

            std::string hashedPass = picosha2::hash256_hex_string((UserPassword+salt));
            UserPassword.clear(); //no except this cannot fail

            query.prepare("INSERT INTO public.\"User\" (username, datejoined, password, salt, email)" // public.\"User\" is required since in psql its a keyword
                          "VALUES (?, ?, ?, ?, ?)");
            query.bindValue(0, QString::fromStdString(UserName));
            query.bindValue(1, QDateTime::currentDateTimeUtc());
            query.bindValue(2, QString::fromStdString(hashedPass));
            query.bindValue(3, QString::fromStdString(salt));
            query.bindValue(4, QString::fromStdString(Email));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
            }

            hashedPass.clear();


        }
        catch (const std::exception& e) {
            std::cerr << "C++ error: " << e.what() << std::endl;
        }
    }

    // log the database and driver details for a failed SQL operation
    static void PrintSqlError(const QSqlError& error) {
        qDebug() << "PostgreSQL Error:" << error.text();
        qDebug() << "Database Error:" << error.databaseText();
        qDebug() << "Driver Error:" << error.driverText();
        qDebug() << "Error Code:" << error.nativeErrorCode();
    }

    // check whether a username already exists, ignoring case
    static bool UsernameChecker(std::string UN) {

        std::cout << "in usernameCheck\n";
        //set Username
        std::string UserName = UN;

        if (UserName == "") {
            return false; //bad string
        }

        try {
            QSqlDatabase db = Utils::GetConn();
            QSqlQuery query(db);

            //this statement should be optimized this is essentially a select * statement
            if (!query.prepare( //apprently select 1 just checks whether it exist or not rather than retrieving the whole user db
                    "SELECT 1 FROM public.\"User\" WHERE LOWER(username) = LOWER(?) LIMIT 1"
                    )) {
                qDebug() << "UsernameChecker: Prepare failed";
                Utils::PrintSqlError(query.lastError());
                return false;
            }
            query.addBindValue(QString::fromStdString(UserName));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            return query.next();
        }
        catch (const std::exception& e) {
                std::cerr << "C++ error: " << e.what() << std::endl;
                return false;
            }
        return false; //assuming somthing failed we will return false
    }

    //check whether an email address already exists, ignoring case
    static bool EmailChecker(std::string EM) {

        //initlize user and pass
        std::string Email = EM;

        if (Email == "") {
            return false; //bad string
        }

        try {
            QSqlDatabase db = Utils::GetConn();
            QSqlQuery query(db);

            if (!query.prepare(
                    "SELECT 1 FROM public.\"User\" WHERE LOWER(email) = LOWER(?) LIMIT 1"
                    )) {
                qDebug() << "Prepare failed:";
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            query.addBindValue(QString::fromStdString(Email));

            if (!query.exec()) {
                qDebug() << "Execute failed:";
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            return query.next();
        }
        catch (const std::exception& e) {
            std::cerr << "C++ error: " << e.what() << std::endl;
            return false;
        }

        return false; //assuming somthing failed we will return false
    }

    //check the credentials and set up the user's session
    static bool Login(std::string Email, std::string UserPassword) {

        try {
            //create the query
            QSqlDatabase db = Utils::GetConn();
            QSqlQuery query(db);

            if (Email.size() <= 0) {
                return false;
            }

            if (UserPassword.size() <= 0) {
                return false;
            }

            //get the users salt
            query.prepare("SELECT salt FROM public.\"User\" WHERE LOWER(email) = LOWER(?)");
            query.bindValue(0, QString::fromStdString(Email));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            std::string salt;

            if (query.next()) {
                salt = query.value(0).toString().trimmed().toStdString();
            } else {
                return false;
            }

            query.finish();



            //hash the users password with the salt
            std::string hashedPass = picosha2::hash256_hex_string((UserPassword+salt));
            UserPassword.clear(); //clears the password string
            //check if the email and password match
            query.prepare("SELECT userid FROM public.\"User\" "
                          "WHERE LOWER(email) = LOWER(?) AND password = ?");

            query.bindValue(0, QString::fromStdString(Email));
            query.bindValue(1, QString::fromStdString(hashedPass));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            hashedPass.clear();

            bool foundMatch = false;
            QVariant userID;

            if (query.next()) {
                userID = query.value(0);
                foundMatch = true;
            }

            query.finish();

            if (foundMatch) { //create a session token

                std::string token;

                //generate a random session token
                for (int i = 0; i < 8; i++) {
                    token += std::to_string(QRandomGenerator::system()->generate());
                    token += ":";
                }

                token = picosha2::hash256_hex_string(token);

                //update the users session token
                query.prepare("UPDATE public.\"User\" SET sessiontoken = ? "
                              "WHERE userid = ?");

                query.bindValue(0, QString::fromStdString(token));
                query.bindValue(1, userID);

                if (!query.exec()) {
                    Utils::PrintSqlError(query.lastError());
                    return false;
                }

                if (query.numRowsAffected() != 1) {
                    return false;
                }

                sessionID = token;
                currentUserID = userID.toInt();

                return true;
            }

        }
        catch (const std::exception& e) {
            std::cerr << "C++ error: " << e.what() << std::endl;
        }

        return false;
    }

    // Send an email and clear its saved draft in the same transaction.
    static bool SendEmail(std::string Email, std::string Subject, std::string Body,
                          const QDate &date = QDate(), int draftID = 0) {

        try {

            //create the query
            QSqlDatabase db = Utils::GetConn();
            QSqlQuery query(db);

            if (Email.empty() || Body.empty() || Utils::currentUserID <= 0) {
                return false;
            }

            //get the recipients userid
            query.prepare("SELECT userid FROM public.\"User\" "
                          "WHERE LOWER(email) = LOWER(?)");

            query.bindValue(0, QString::fromStdString(Email));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                return false;
            }

            int receiverID;

            if (query.next()) {
                receiverID = query.value(0).toInt();
            } else {
                return false;
            }

            query.finish();

            //start the transaction
            if (!db.transaction()) {
                Utils::PrintSqlError(db.lastError());
                return false;
            }

            // Remove the draft only if sending commits.
            if (draftID != 0) {
                query.prepare("DELETE FROM public.email_drafts WHERE userid = ? AND draftid = ?");
                query.addBindValue(Utils::currentUserID);
                query.addBindValue(draftID);
                if (!query.exec() || query.numRowsAffected() != 1) {
                    Utils::PrintSqlError(query.lastError());
                    query.finish();
                    db.rollback();
                    return false;
                }
                query.finish();
            }

            //create the message
            if (date.isValid()) {
                query.prepare("INSERT INTO public.messages (userid, subject, message, calendar_date) "
                              "VALUES (?, ?, ?, ?) RETURNING messageid");
                query.bindValue(3, date);
            } else {
                query.prepare("INSERT INTO public.messages (userid, subject, message) "
                              "VALUES (?, ?, ?) RETURNING messageid");
            }

            query.bindValue(0, Utils::currentUserID);
            query.bindValue(1, QString::fromStdString(Subject));
            query.bindValue(2, QString::fromStdString(Body));

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                db.rollback();
                return false;
            }

            int messageID;

            if (query.next()) {
                messageID = query.value(0).toInt();
            } else {
                query.finish();
                db.rollback();
                return false;
            }

            query.finish();

            //insert the recipient into the join table
            query.prepare("INSERT INTO public.messagesrecieved "
                          "(messageid, receiverid) VALUES (?, ?)");

            query.bindValue(0, messageID);
            query.bindValue(1, receiverID);

            if (!query.exec()) {
                Utils::PrintSqlError(query.lastError());
                db.rollback();
                return false;
            }

            //commit the transaction
            if (!db.commit()) {
                Utils::PrintSqlError(db.lastError());
                db.rollback();
                return false;
            }

            return true;

        }
        catch (const std::exception& e) {
            std::cerr << "C++ error: " << e.what() << std::endl;
        }

        return false;
    }

}; //end of class
