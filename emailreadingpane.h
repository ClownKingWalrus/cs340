#ifndef EMAILREADINGPANE_H
#define EMAILREADINGPANE_H

#include <QPixmap>
#include <QTextBrowser>

class EmailReadingPane : public QTextBrowser
{
public:
    using QTextBrowser::QTextBrowser;

    void SetBackdrop(const QString &path);

protected:
    void paintEvent(QPaintEvent *event) override;
    void scrollContentsBy(int dx, int dy) override;

private:
    QString photoPath;
    QPixmap photo;
};

#endif // EMAILREADINGPANE_H
