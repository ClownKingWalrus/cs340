#ifndef SIGNUP_H
#define SIGNUP_H

#include <QMainWindow>

namespace Ui {
class SignUp;
}
class Login;

class SignUp : public QMainWindow
{
    Q_OBJECT
public:

    explicit SignUp(QWidget *parent = nullptr);
    ~SignUp();

public:
    Ui::SignUp *ui;
private:
    bool over18 = false;
    Login* loginWindow = nullptr;

private slots:
    void on_YesButton_clicked();
    void on_NoButton_clicked();
    void on_SignUp2_clicked();

    void on_Login2_clicked();

protected:
    void resizeEvent(QResizeEvent* event) override;
};

#endif // SIGNUP_H