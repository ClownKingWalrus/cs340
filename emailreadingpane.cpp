#include "emailreadingpane.h"
#include <QPainter>

//loads the reading panes background and let it show through the text viewport
void EmailReadingPane::SetBackdrop(const QString &path)
{
    if (path == photoPath) {
        return;
    }

    photoPath = path;
    photo = path.isEmpty() ? QPixmap() : QPixmap(path);
    setStyleSheet(photo.isNull() ? QString() : "QTextBrowser { background-color: transparent; }");
    viewport()->update();
}

//paint one dimmed photo across the viewport before drawing the message <this is for the background of the email reading pane>
void EmailReadingPane::paintEvent(QPaintEvent *event)
{
    if (!photo.isNull()) {
        QPainter painter(viewport());
        const QRect area = viewport()->rect();
        QRect cover(QPoint(), photo.size().scaled(area.size(), Qt::KeepAspectRatioByExpanding));
        cover.moveCenter(area.center());
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawPixmap(cover, photo);
        painter.fillRect(area, QColor(25, 21, 31, 150));
    }
    QTextBrowser::paintEvent(event);
}

//redraw the fixed photo when the message scrolls
void EmailReadingPane::scrollContentsBy(int dx, int dy)
{
    QTextBrowser::scrollContentsBy(dx, dy);
    if (!photo.isNull()) {
        viewport()->update();
    }
}
