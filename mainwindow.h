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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void LoadEmails();


private slots:
    void on_Quit_Button_clicked();

    void on_File_Button_pressed();

    void on_EmailList_currentRowChanged(int row);

private:
    Ui::MainWindow *ui;

    QList<Email> emails;

    void DisplayEmail(const Email &email);
    void ResetEmailContent();
    void CreateEmail();
};
#endif // MAINWINDOW_H
