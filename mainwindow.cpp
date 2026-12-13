#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "databasehandler.h"
#include "emailcalendar.h"
#include "wildlifephotos.h"
#include <iostream>
#include <QMessageBox>
#include <QDialog>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QCalendarWidget>
#include <QMenu>
#include <QSettings>
#include <QLocale>
#include <QUrl>
#include <QResizeEvent>
#include <QImageReader>
#include <QPainter>
#include <QPixmap>
#include <QScrollBar>
#include <QJsonObject>
#include <QTimer>
#include "HelperFile.h"
#include <algorithm>

// Add a calendar photo or envelope marker beside each email.
static void AddEmailListItem(QListWidget &list, const Email &email)
{
    const QString subject = email.subject.isEmpty() ? "(No Subject)" : email.subject;
    auto *item = new QListWidgetItem(email.senderUsername + "\n" + subject, &list);
    if (email.calendarDate.isValid()) {
        const QJsonObject photo = WildlifePhotos::DailyPhoto(email.calendarDate, 0);
        const QPixmap image(WildlifePhotos::PhotoPath(photo));
        if (!image.isNull()) {
            const QSize size = list.iconSize();
            const QPixmap cover = image.scaled(size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            item->setIcon(cover.copy((cover.width() - size.width()) / 2,
                                     (cover.height() - size.height()) / 2,
                                     size.width(), size.height()));
        }
        item->setToolTip(QLocale().toString(email.calendarDate, QLocale::LongFormat));
    }
    if (item->icon().isNull()) {
        QPixmap marker(list.iconSize());
        marker.fill(QColor(68, 54, 78));
        QPainter painter(&marker);
        painter.setWindow(0, 0, 48, 48);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor(168, 242, 219), 2));
        painter.drawRoundedRect(QRectF(10, 14, 28, 20), 3, 3);
        painter.drawLine(QPointF(11, 16), QPointF(24, 25));
        painter.drawLine(QPointF(24, 25), QPointF(37, 16));
        painter.end();
        item->setIcon(marker);
    }
}

//sets up the home mail and calander view
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    darkStyle = styleSheet();
    ui->EmailList->setIconSize(QSize(48, 48));

    calendar = new EmailCalendar(this);
    calendarPhotoDetails = new QTextBrowser(this);
    calendarPhotoDetails->setObjectName("CalendarPhotoDetails");
    calendarPhotoDetails->setOpenExternalLinks(true);
    QHBoxLayout *calendarLayout = new QHBoxLayout;
    calendarLayout->addWidget(calendar, 3);
    calendarLayout->addWidget(calendarPhotoDetails, 2);
    ui->verticalLayout_4->addLayout(calendarLayout);
    calendar->hide();
    calendarPhotoDetails->hide();
    connect(calendar, &QCalendarWidget::activated, this, &MainWindow::ShowDayEmails);
    connect(calendar, &QCalendarWidget::selectionChanged, this, &MainWindow::ShowCalendarPhoto);

    ui->menuOutView->addAction(ui->actionNew_Email);
    connect(ui->actionNew_Email, &QAction::triggered, this, [this]() {
        CreateEmail();
    });
    ui->EmailContent->setOpenLinks(false);
    connect(ui->EmailContent, &QTextBrowser::anchorClicked, this, [this](const QUrl &link) {
        if (link.scheme() == "day") {
            const QDate date = QDate::fromString(link.path(), Qt::ISODate);
            if (date.isValid()) {
                ShowDayEmails(date);
            }
        }
    });

    QTimer *dayTimer = new QTimer(this);
    connect(dayTimer, &QTimer::timeout, this, [this, day = QDate::currentDate()]() mutable {
        const QDate today = QDate::currentDate();
        if (day != today && calendar->isHidden() && ui->EmailList->currentRow() < 0) {
            ResetEmailContent();
        }
        day = today;
    });
    dayTimer->start(60000);
    ResetEmailContent();
}

// Release the main window's UI wrapper.
MainWindow::~MainWindow()
{
    delete ui;
}

//fits the wildlife photos to the resized window.
void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (calendar) {
        QTimer::singleShot(0, this, [this]() {
            const int row = ui->EmailList->currentRow();
            if (!calendar->isHidden()) {
                ShowCalendarPhoto();
            } else if (row < 0) {
                ResetEmailContent();
            } else if (row < emails.size()) {
                QScrollBar *scrollBar = ui->EmailContent->verticalScrollBar();
                const int scroll = scrollBar->value();
                DisplayEmail(emails[row], ui->EmailContent);
                scrollBar->setValue(scroll);
            }
        });
    }
}

// Close OutView thanks nathan :[]
void MainWindow::on_Quit_Button_clicked()
{
    QApplication::quit();
}


// opens the menu for creating a email aka composing window, creating a draft, and also swapping the themes :[
void MainWindow::on_File_Button_pressed()
{
    QMenu myMenu(this);
    myMenu.addAction(ui->actionNew_Email);
    myMenu.addAction("Save Draft", this, [this]() { CreateEmail(true); });

    QMenu *settingsMenu = myMenu.addMenu("Settings");
    settingsMenu->addAction("Light Mode", this, &MainWindow::SetLightMode);
    settingsMenu->addAction("Dark Mode", this, [this]() {
        setStyleSheet(darkStyle);
        on_EmailList_currentRowChanged(ui->EmailList->currentRow());
        if (!calendar->isHidden()) {
            ShowCalendarPhoto();
        }
    });

    myMenu.exec(ui->File_Button->mapToGlobal(QPoint(0, ui->File_Button->height())));
}

//blinds you forever, do it i dare you
void MainWindow::SetLightMode()
{
    QString lightStyle = darkStyle;
    lightStyle.replace("rgb(25, 21, 31)", "rgb(248, 250, 252)")
              .replace("rgb(33, 26, 41)", "rgb(238, 242, 247)")
              .replace("rgb(42, 32, 51)", "rgb(255, 255, 255)")
              .replace("rgb(248, 237, 247)", "rgb(15, 23, 42)")
              .replace("rgb(232, 219, 235)", "rgb(30, 41, 59)")
              .replace("rgb(210, 190, 218)", "rgb(71, 85, 105)")
              .replace("rgb(182, 164, 190)", "rgb(71, 85, 105)")
              .replace("rgb(172, 151, 182)", "rgb(100, 116, 139)")
              .replace("rgb(98, 76, 112)", "rgb(148, 163, 184)")
              .replace("rgb(121, 216, 192)", "rgb(38, 118, 107)")
              .replace("rgb(68, 54, 78)", "rgb(203, 213, 225)");
    setStyleSheet(lightStyle);
    on_EmailList_currentRowChanged(ui->EmailList->currentRow());
    if (!calendar->isHidden()) {
        ShowCalendarPhoto();
    }
}

//refreshes the mail list and return to Home
void MainWindow::on_Home_Button_clicked()
{
    on_Email_Button_clicked();
    LoadEmails();
}

//open the message text size menu, lets you choose between large and smaller text
void MainWindow::on_View_Button_clicked()
{
    QMenu myMenu(this);
    myMenu.addAction("Larger Email Text", this, [this]() {
        ResizeEmailText(4);
    });
    myMenu.addAction("Smaller Email Text", this, [this]() {
        ResizeEmailText(-4);
    });
    myMenu.exec(ui->View_Button->mapToGlobal(QPoint(0, ui->View_Button->height())));
}

//clamps the text within a set range
void MainWindow::ResizeEmailText(int change)
{
    emailTextSize = std::clamp(emailTextSize + change, 9, 31);
    on_Email_Button_clicked();
    on_EmailList_currentRowChanged(ui->EmailList->currentRow());
}

//ngl im not explaining this function
void MainWindow::on_Help_Button_clicked()
{
    QMessageBox::information(this, "OutView Help",
                             "Use Home to refresh your inbox and Email to read messages.\n"
                             "Use File to write an email, save a draft, or change the theme.\n"
                             "Use View to resize message text and Calendar to browse dates.");
}

//shows the home menu essentially but with a reading pane (hides calander)
void MainWindow::on_Email_Button_clicked()
{
    calendar->hide();
    calendarPhotoDetails->hide();
    ui->EmailList->show();
    ui->EmailContent->show();
    ui->Delete_Email_Button->setEnabled(ui->EmailList->currentRow() >= 0);
}

//opens the calander
void MainWindow::on_Calendar_Button_clicked()
{
    ui->EmailList->hide();
    ui->EmailContent->hide();
    ui->Delete_Email_Button->setEnabled(false);
    calendar->show();
    calendarPhotoDetails->show();
    QTimer::singleShot(0, this, &MainWindow::ShowCalendarPhoto);
    if (!calendar->LoadDates()) {
        statusBar()->showMessage("Could not load calendar dates.", 5000);
    }
}

//opens the calander photo
void MainWindow::ShowCalendarPhoto()
{
    const QDate date = calendar->selectedDate();
    const QJsonObject photo = WildlifePhotos::DailyPhoto(date, 0);
    const QString path = WildlifePhotos::PhotoPath(photo);
    const QSize available = (calendarPhotoDetails->viewport()->size() - QSize(12, 225))
                                .expandedTo(QSize(1, 100));
    const QSize original = QImageReader(path).size();
    const QSize display = original.scaled(available.boundedTo(original), Qt::KeepAspectRatio);
    if (!display.isValid()) {
        calendarPhotoDetails->clear();
        return;
    }
    const QString name = photo.value("name").toString().toHtmlEscaped();
    const QString species = photo.value("scientificName").toString().toHtmlEscaped();
    const QString dateLabel = QLocale().toString(date, "dddd, MMMM d").toHtmlEscaped();
    QString content = QString("<div align='center'>"
                              "<p><img src='%1' width='%2' height='%3' alt='%4'></p>"
                              "<p>%5</p><h2>%4</h2><p><i>%6</i></p></div>")
                          .arg(path).arg(display.width()).arg(display.height()).arg(name, dateLabel, species);
    const QJsonObject fact = WildlifePhotos::FactsFor(photo);
    if (!fact.isEmpty()) {
        const QString note = photo.value("detail").toString().toHtmlEscaped();
        const QString about = fact.value("text").toString().toHtmlEscaped();
        const QString source = fact.value("source").toString().toHtmlEscaped();
        const QString detailSource = fact.value("detailSource").toString().toHtmlEscaped();
        const QString assessmentSource = fact.value("assessmentSource").toString().toHtmlEscaped();
        const QString taxonomySource = fact.value("taxonomySource").toString().toHtmlEscaped();
        const QString observationSource = fact.value("observationSource").toString().toHtmlEscaped();
        const QString accent = styleSheet() == darkStyle ? "rgb(121, 216, 192)" : "rgb(33, 105, 95)";
        content += QString("<p>%1 %2</p><p><a href=\"%3\" style='color: %4;'>%5</a>")
                       .arg(note, about, source, accent,
                            fact.contains("status") ? "IUCN assessment" : "Fact source");
        if (!detailSource.isEmpty()) {
            content += QString(" &nbsp; <a href=\"%1\" style='color: %2;'>Natural history</a>")
                           .arg(detailSource, accent);
        }
        if (!assessmentSource.isEmpty()) {
            content += QString(" &nbsp; <a href=\"%1\" style='color: %2;'>IUCN assessment</a>")
                           .arg(assessmentSource, accent);
        }
        if (!taxonomySource.isEmpty()) {
            content += QString(" &nbsp; <a href=\"%1\" style='color: %2;'>Classification</a>")
                           .arg(taxonomySource, accent);
        }
        if (!observationSource.isEmpty()) {
            content += QString(" &nbsp; <a href=\"%1\" style='color: %2;'>Photo record</a>")
                           .arg(observationSource, accent);
        }
        content += "</p>";
    }
    calendarPhotoDetails->setHtml(content);
}

//add a confirmation for deleting the email
bool MainWindow::DeleteEmail(int id, QWidget *parent)
{
    if (QMessageBox::question(parent, "Delete Email", "Remove this email from your mail and calendar?",
                              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        return false;
    }

    DatabaseHandler dbHandler;
    if (!dbHandler.deleteEmail(id)) {
        QMessageBox::warning(parent, "Delete Email", "Could not delete the email.");
        return false;
    }
    return true;
}

//delete the selected mail, then refresh so no ghost mail
void MainWindow::on_Delete_Email_Button_clicked()
{
    const int row = ui->EmailList->currentRow();
    if (row >= 0 && DeleteEmail(emails[row].messageId, this)) {
        LoadEmails();
    }
}

//opens a list of emails by the date chosen
void MainWindow::ShowDayEmails(const QDate &date)
{
    DatabaseHandler dbHandler;
    bool loaded;
    QList<Email> dayEmails = dbHandler.loadEmails(0, date, &loaded);

    QDialog dialog(this);
    dialog.setWindowTitle(date.toString("dddd, MMMM d, yyyy"));
    dialog.resize(650, 400);
    QVBoxLayout layout(&dialog);
    QHBoxLayout *panes = new QHBoxLayout;
    QListWidget list;
    list.setIconSize(QSize(48, 48));
    QTextBrowser preview;
    QPushButton deleteButton("Delete Email");
    layout.addLayout(panes);
    panes->addWidget(&list, 1);
    panes->addWidget(&preview, 2);
    layout.addWidget(&deleteButton, 0, Qt::AlignRight);
    deleteButton.setEnabled(!dayEmails.isEmpty());

    for (const Email &email : dayEmails) {
        AddEmailListItem(list, email);
    }
    connect(&list, &QListWidget::currentRowChanged, &dialog, [&](int row) {
        if (row >= 0 && row < dayEmails.size()) {
            DisplayEmail(dayEmails[row], &preview);
        }
    });
    connect(&deleteButton, &QPushButton::clicked, &dialog, [&]() {
        const int row = list.currentRow();
        if (row < 0 || !DeleteEmail(dayEmails[row].messageId, &dialog)) {
            return;
        }
        dayEmails.removeAt(row);
        delete list.takeItem(row);
        if (dayEmails.isEmpty()) {
            preview.setPlainText("No emails for this day.");
            deleteButton.setEnabled(false);
        } else {
            list.setCurrentRow(std::min(row, list.count() - 1));
            DisplayEmail(dayEmails[list.currentRow()], &preview);
        }
        LoadEmails();
    });
    if (dayEmails.isEmpty()) {
        preview.setPlainText(loaded ? "No emails for this day." : "Could not load emails.");
    } else {
        list.setCurrentRow(0);
    }
    dialog.exec();
}

//loads the drafts panel
void MainWindow::on_Drafts_Button_clicked()
{
    DatabaseHandler dbHandler;
    QList<Draft> drafts;
    if (!dbHandler.loadDrafts(drafts)) {
        QMessageBox::warning(this, "Drafts", "Could not load drafts.");
        return;
    }

    QSettings settings("OutView", "OutView");
    settings.beginGroup(QString("drafts/%1").arg(Utils::currentUserID));
    const bool hasLocalDraft = settings.contains("recipient");
    if (hasLocalDraft) {
        drafts.append({0, settings.value("recipient").toString(),
                       settings.value("subject").toString(), settings.value("body").toString(),
                       settings.value("date").toDate()});
    }
    if (drafts.isEmpty()) {
        QMessageBox::information(this, "Drafts", "No saved drafts.");
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Drafts");
    dialog.resize(400, 300);
    QVBoxLayout layout(&dialog);
    QListWidget list;
    QDialogButtonBox buttons(QDialogButtonBox::Open | QDialogButtonBox::Cancel);
    QPushButton *deleteButton = buttons.addButton("Delete Draft", QDialogButtonBox::ActionRole);
    layout.addWidget(&list);
    layout.addWidget(&buttons);
    for (const Draft &draft : drafts) {
        list.addItem(draft.subject.isEmpty() ? "(No Subject)" : draft.subject);
    }
    list.setCurrentRow(0);
    connect(&list, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(deleteButton, &QPushButton::clicked, &dialog, [&]() {
        const int row = list.currentRow();
        if (row < 0 || QMessageBox::question(&dialog, "Delete Draft", "Delete this draft?",
                                            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
            return;
        }
        const int id = drafts[row].id;
        if (id == 0) {
            settings.remove("");
            settings.sync();
        }
        if (id == 0 ? settings.status() != QSettings::NoError : !dbHandler.deleteDraft(id)) {
            QMessageBox::warning(&dialog, "Delete Draft", "Could not delete the draft.");
            return;
        }
        drafts.removeAt(row);
        delete list.takeItem(row);
        deleteButton->setEnabled(!drafts.isEmpty());
        buttons.button(QDialogButtonBox::Open)->setEnabled(!drafts.isEmpty());
    });
    if (dialog.exec() == QDialog::Accepted && list.currentRow() >= 0) {
        const Draft &draft = drafts[list.currentRow()];
        CreateEmail(false, draft, draft.id == 0);
    }
}

//loads ten of the most recent emails
void MainWindow::LoadEmails()
{
    //clear the previous emails
    ui->EmailList->clear();
    emails.clear();

    //load the emails from the database
    DatabaseHandler dbHandler;
    emails = dbHandler.loadEmails(10);
    calendar->LoadDates();

    //populate the email list
    for (const Email &email : emails) {
        AddEmailListItem(*ui->EmailList, email);
    }

    ResetEmailContent();
    std::cout << "Loaded Emails: " << emails.size() << "\n";
}

//loads the email content panel
void MainWindow::DisplayEmail(const Email &email, QTextBrowser *preview)
{
    const bool dark = styleSheet() == darkStyle;
    const QString backdrop = dark ? "rgb(33, 26, 41)" : "rgb(238, 242, 247)";
    const QString header = dark ? "rgb(42, 32, 51)" : "rgb(248, 250, 252)";
    const QString paper = dark ? "rgb(47, 37, 55)" : "rgb(255, 255, 255)";
    const QString border = dark ? "rgb(98, 76, 112)" : "rgb(203, 213, 225)";
    const QString width = preview == ui->EmailContent && preview->viewport()->width() > 864
                              ? "840" : "100%";
    if (preview != ui->EmailContent) {
        preview->setStyleSheet("QTextBrowser { background-color: " + backdrop + "; }");
    }
    QString content = QString("<div style='font-size: %1px;'>"
                              "<table align='center' width='%2' cellpadding='18' cellspacing='0' "
                              "style='border: 1px solid %3;'>"
                              "<tr><td style='background-color: %4;'>")
                          .arg(emailTextSize).arg(width, border, header);

    //display the subject
    content += QString("<h1 style='font-size: %1px;'>").arg(emailTextSize + 13);
    content += (email.subject.isEmpty() ? "(No Subject)" : email.subject.toHtmlEscaped()) + QString("</h1>");

    //display the sender
    content += "<p><b>From:</b> ";
    content += email.senderUsername.toHtmlEscaped();
    content += "</p>";

    //display the recipients
    content += "<p><b>To:</b> ";

    for (int i = 0; i < email.recipients.size(); ++i) {

        content += email.recipients[i].username.toHtmlEscaped();

        if (i < email.recipients.size() - 1) {
            content += ", ";
        }
    }

    content += "</p>";
    if (email.calendarDate.isValid()) {
        content += "<p><b>Calendar date:</b> " +
                   QLocale().toString(email.calendarDate, QLocale::LongFormat).toHtmlEscaped() + "</p>";
    }
    content += "</td></tr><tr><td style='background-color: " + paper +
               "; border-top: 1px solid " + border + ";'>";

    //display the email body
    content += "<p style='white-space: pre-wrap;'>";
    content += email.body.toHtmlEscaped();
    content += "</p></td></tr></table></div>";

    preview->setHtml(content);

    if (preview == ui->EmailContent) {
        const QString path = email.calendarDate.isValid()
                                 ? WildlifePhotos::PhotoPath(WildlifePhotos::DailyPhoto(email.calendarDate, 0))
                                 : ":/resources/img/mail-background-acadia.jpg";
        ui->EmailContent->SetBackdrop(path);
    }
}

//displays current email or returns home
void MainWindow::on_EmailList_currentRowChanged(int row)
{
    ui->Delete_Email_Button->setEnabled(calendar->isHidden() && row >= 0 && row < emails.size());
    //make sure the selected email exists
    if (row < 0 || row >= emails.size()) {
        ResetEmailContent();
        return;
    }

    DisplayEmail(emails[row], ui->EmailContent);
}

//displays the upcoming emails, and 2 images (this is for the home page)
void MainWindow::ResetEmailContent()
{
    ui->EmailContent->SetBackdrop(QString());
    const bool dark = styleSheet() == darkStyle;
    const QString accent = dark ? "rgb(121, 216, 192)" : "rgb(33, 105, 95)";
    const QString panel = dark ? "rgb(42, 32, 51)" : "rgb(238, 242, 247)";
    const QString muted = dark ? "rgb(182, 164, 190)" : "rgb(71, 85, 105)";
    const QString frame = dark ? "rgb(98, 76, 112)" : "rgb(148, 163, 184)";
    const QDate today = QDate::currentDate();
    const QString dateLabel = QLocale().toString(today, "dddd, MMMM d").toHtmlEscaped();
    QString content = QString("<div style='font-size: %1px;'>"
                              "<p style='color: %2;'>%3</p>"
                              "<h1 style='font-size: %4px;'>Home</h1>"
                              "<table width='100%' cellspacing='8' cellpadding='0'><tr>"
                              "<td width='37%' valign='top'><h2>Upcoming dates</h2>")
                          .arg(emailTextSize).arg(accent, dateLabel).arg(emailTextSize + 17);

    const auto &dates = calendar->Dates();
    auto next = dates.lowerBound(today);
    if (next == dates.cend()) {
        content += "<p>No upcoming dated emails.</p>";
    } else {
        content += "<table width='100%' cellspacing='4' cellpadding='8'>";
        for (; next != dates.cend(); ++next) {
            const QString day = QLocale().toString(next.key(), "ddd, MMM d").toHtmlEscaped();
            content += QString("<tr><td style='background-color: %1;'><a href='day:%2' style='color: %3;'><b>%4</b></a>"
                               "<br><span style='color: %5;'>%6</span></td></tr>")
                           .arg(panel, next.key().toString(Qt::ISODate), accent, day, muted,
                                next.value() == 1 ? "1 email" : QString("%1 emails").arg(next.value()));
        }
        content += "</table>";
    }
    const QJsonObject photos[] = {WildlifePhotos::DailyPhoto(today, 0),
                                  WildlifePhotos::DailyPhoto(today, 1)};
    const QString paths[] = {WildlifePhotos::PhotoPath(photos[0]), WildlifePhotos::PhotoPath(photos[1])};
    const QSize originals[] = {QImageReader(paths[0]).size(), QImageReader(paths[1]).size()};
    const QSize viewport = ui->EmailContent->viewport()->size();
    const int galleryWidth = std::max(100, (viewport.width() - 34) * 63 / 100);
    const int galleryHeight = std::max(240, viewport.height() - emailTextSize * 5 - 45);
    const bool sideBySide = galleryWidth >= 640 && originals[0].isValid() && originals[1].isValid();
    const int photoWidth = galleryWidth - (sideBySide ? 52 : 32);
    int photoHeight = (galleryHeight - 40) / 2;
    if (sideBySide) {
        // Give both photos the same height while preserving their proportions.
        const double combinedAspect = double(originals[0].width()) / originals[0].height() +
                                      double(originals[1].width()) / originals[1].height();
        photoHeight = std::min(galleryHeight - 36, int(photoWidth / combinedAspect));
    }

    content += "</td><td width='63%' valign='top' align='center'>"
               "<table align='center' cellspacing='8' cellpadding='0'>";
    if (sideBySide) {
        content += "<tr>";
    }
    for (int slot = 0; slot < 2; ++slot) {
        if (!originals[slot].isValid()) {
            continue;
        }
        const QSize size = originals[slot].scaled(photoWidth, photoHeight, Qt::KeepAspectRatio);
        const QString name = photos[slot].value("name").toString().toHtmlEscaped();
        if (!sideBySide) {
            content += "<tr>";
        }
        content += QString("<td align='center' valign='top' style='padding: 6px; "
                           "border: 1px solid %1; background-color: %2;'>"
                           "<img src='%3' width='%4' height='%5' alt=\"%6\"><br>"
                           "<span style='color: %7;'>%6</span></td>")
                       .arg(frame, panel, paths[slot]).arg(size.width()).arg(size.height()).arg(name, muted);
        if (!sideBySide) {
            content += "</tr>";
        }
    }
    if (sideBySide) {
        content += "</tr>";
    }
    ui->EmailContent->setHtml(content + "</table></td></tr></table></div>");
}
