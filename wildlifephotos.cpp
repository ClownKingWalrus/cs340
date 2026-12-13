#include "wildlifephotos.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

namespace WildlifePhotos {

//selects 1 of the two photos paired for the specified date on a rotation.
//this is used to create the illusion of hidden creatures which are displayed in home
QJsonObject DailyPhoto(const QDate &date, int slot)
{
    static const QJsonArray photos = []() {
        QFile file(":/resources/wildlife/photos.json");
        if (!file.open(QIODevice::ReadOnly)) {
            return QJsonArray();
        }
        return QJsonDocument::fromJson(file.readAll()).array();
    }();//calls the lambda immediatly for init

    const qsizetype days = photos.size() / 2;
    if (days == 0) {
        return {};
    }
    const qint64 offset = QDate(2026, 1, 1).daysTo(date);
    const qint64 day = (offset % days + days) % days;
    return photos.at(day * 2 + slot).toObject();
}

//creates the photo path using base path + its value
QString PhotoPath(const QJsonObject &photo)
{
    return ":/resources/wildlife/" + photo.value("file").toString();
}

//grabs the facts for the photo in question in our data folder, however will fallback to the gorup/family for a fact
QJsonObject FactsFor(const QJsonObject &photo)
{
    static const QJsonObject facts = []() {
        QFile file(":/resources/wildlife/facts.json");
        if (!file.open(QIODevice::ReadOnly)) {
            return QJsonObject();
        }
        return QJsonDocument::fromJson(file.readAll()).object();
    }();
    const QJsonObject animal = facts.value(photo.value("scientificName").toString()).toObject();
    return animal.isEmpty() ? facts.value(photo.value("group").toString()).toObject() : animal;
}

} // this is a namespace, WildlifePhotos::function() no need for a class
