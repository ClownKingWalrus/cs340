#ifndef WILDLIFEPHOTOS_H
#define WILDLIFEPHOTOS_H

#include <QDate>
#include <QJsonObject>
#include <QString>

namespace WildlifePhotos {
QJsonObject DailyPhoto(const QDate &date, int slot);
QString PhotoPath(const QJsonObject &photo);
QJsonObject FactsFor(const QJsonObject &photo);
}

#endif // WILDLIFEPHOTOS_H
