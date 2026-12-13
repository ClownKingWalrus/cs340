#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "email.h"
#include <QList>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class EmailCalendar;
class QTextBrowser;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void LoadEmails();

protected:
    void resizeEvent(QResizeEvent *event) override;

private slots:
    // Close OutView thanks nathan :[]
    void on_Quit_Button_clicked();
    // opens the menu for creating a email aka composing window, creating a draft, and also swapping the themes :[
    void on_File_Button_pressed();
    //refreshes the mail list and return to Home
    void on_Home_Button_clicked();
    //open the message text size menu, lets you choose between large and smaller text
    void on_View_Button_clicked();
    //ngl im not explaining this function
    void on_Help_Button_clicked();
    //shows the home menu essentially but with a reading pane (hides calander)
    void on_Email_Button_clicked();
    //opens the calander
    void on_Calendar_Button_clicked();
    //loads the drafts panel
    void on_Drafts_Button_clicked();
    //delete the selected mail, then refresh so no ghost mail
    void on_Delete_Email_Button_clicked();
    //displays current email or returns home
    void on_EmailList_currentRowChanged(int row);

private:
    Ui::MainWindow *ui;

    QList<Email> emails;
    EmailCalendar *calendar = nullptr;
    QTextBrowser *calendarPhotoDetails;
    QString darkStyle;
    int emailTextSize = 15; //keeps track of size of text

    //loads the email content panel
    void DisplayEmail(const Email &email, QTextBrowser *preview);
    //displays the upcoming emails, and 2 images (this is for the home page)
    void ResetEmailContent();
    //clamps the text within a set range
    void ResizeEmailText(int change);
    //opens the composer window to send a email or draft one
    void CreateEmail(bool draftOnly = false, const Draft &draft = Draft(),
                     bool localDraft = false);
    //opens a list of emails by the date chosen
    void ShowDayEmails(const QDate &date);
    //opens the calander photo
    void ShowCalendarPhoto();
    //add a confirmation for deleting the email
    bool DeleteEmail(int id, QWidget *parent);
    //blinds you forever, do it i dare you
    void SetLightMode();
};
#endif // MAINWINDOW_H
