#ifndef EMAILCALENDAR_H
#define EMAILCALENDAR_H

#include <QCalendarWidget>
#include <QHash>
#include <QMap>
#include <QPixmap>

//the point of this class is to help create the pictures and load the dates (on the calander)
// where the user may or may not have a assosiated email with the date then it
// will add a +1 or +2
class EmailCalendar : public QCalendarWidget
{
public:
    explicit EmailCalendar(QWidget *parent);

    //loads the literal amount of emails amount from each date for the calander IE +1 +2 ect
    bool LoadDates();
    const QMap<QDate, int> &Dates() const;

protected:
    //the purpose of this function is that it literally draws the calanders cells with the img, email count, and borders
    void paintCell(QPainter *painter, const QRect &rect, QDate date) const override;

private:
    QMap<QDate, int> dates;
    mutable QHash<QString, QPixmap> photos;
};

#endif // EMAILCALENDAR_H
