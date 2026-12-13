#include "emailcalendar.h"
#include "databasehandler.h"
#include "wildlifephotos.h"
#include <QImageReader>
#include <QPainter>
#include <QTextCharFormat>
#include <algorithm>

//calander heading setup
EmailCalendar::EmailCalendar(QWidget *parent) : QCalendarWidget(parent)
{
    setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    setWeekdayTextFormat(Qt::Saturday, QTextCharFormat());
    setWeekdayTextFormat(Qt::Sunday, QTextCharFormat());
}

//refreshes the signed in users email by date
bool EmailCalendar::LoadDates()
{
    DatabaseHandler dbHandler;
    const bool loaded = dbHandler.loadCalendarDates(dates);
    updateCells();
    return loaded;
}

//this shares the date count with home
const QMap<QDate, int> &EmailCalendar::Dates() const
{
    return dates;
}

//draws the day's photo, date number, border, and email count
void EmailCalendar::paintCell(QPainter *painter, const QRect &rect, QDate date) const
{
    painter->save();
    painter->setClipRect(rect, Qt::IntersectClip);
    const QString path = WildlifePhotos::PhotoPath(WildlifePhotos::DailyPhoto(date, 0));
    auto photo = photos.constFind(path);
    if (photo == photos.cend()) {
        QImageReader reader(path);
        reader.setScaledSize(reader.size().scaled(400, 400, Qt::KeepAspectRatio));
        photo = photos.insert(path, QPixmap::fromImage(reader.read()));
    }
    if (!photo->isNull()) {
        const QSize cover = photo->size().scaled(rect.size(), Qt::KeepAspectRatioByExpanding);
        QRect target(QPoint(), cover);
        target.moveCenter(rect.center());
        painter->setRenderHint(QPainter::SmoothPixmapTransform);
        painter->drawPixmap(target, *photo);
    }

    const bool selected = date == selectedDate();
    const bool currentMonth = date.month() == monthShown();
    painter->fillRect(rect, QColor(25, 21, 31, currentMonth ? 70 : 150));
    if (selected) {
        painter->fillRect(rect, QColor(39, 99, 92, 120));
    }
    painter->setPen(QPen(selected ? QColor(121, 216, 192) : QColor(232, 219, 235, 140),
                        selected ? 2 : 1));
    painter->drawRect(rect.adjusted(1, 1, -1, -1));

    QFont numberFont = painter->font();
    numberFont.setBold(true);
    numberFont.setPixelSize(std::clamp(rect.height() / 4, 14, 23));
    painter->setFont(numberFont);
    const QString day = QString::number(date.day());
    const QRect label(rect.x() + 6, rect.y() + 6,
                      painter->fontMetrics().horizontalAdvance(day) + 12,
                      painter->fontMetrics().height() + 4);
    painter->fillRect(label, selected || date == QDate::currentDate()
                                ? QColor(39, 99, 92) : QColor(25, 21, 31, 230));
    painter->setPen(currentMonth || selected ? Qt::white : QColor(210, 190, 218));
    painter->drawText(label, Qt::AlignCenter, day);

    const int count = dates.value(date);
    if (count > 0) {
        numberFont.setPixelSize(std::clamp(rect.height() / 4, 14, 18));
        painter->setFont(numberFont);
        const QString text = QString("+%1").arg(count);
        const int width = painter->fontMetrics().horizontalAdvance(text) + 16;
        const int height = painter->fontMetrics().height() + 6;
        const QRect badge(rect.right() - width - 4, rect.bottom() - height - 4, width, height);
        painter->setBrush(QColor(168, 242, 219));
        painter->setPen(Qt::NoPen);
        painter->setRenderHint(QPainter::Antialiasing);
        painter->drawRoundedRect(badge, height / 2.0, height / 2.0);
        painter->setPen(QColor(23, 55, 47));
        painter->drawText(badge, Qt::AlignCenter, text);
    }
    painter->restore();
}
