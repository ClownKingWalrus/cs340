#ifndef LOGIN_H
#define LOGIN_H

#include <QMainWindow>
#include "signup.h"

namespace Ui {
class Login;
}
class SignUp;

class Login : public QMainWindow
{
    Q_OBJECT
    explicit Login(SignUp* signupWindow);

public:
    explicit Login(QWidget *parent = nullptr);
    ~Login();

private slots:

    void on_pushButtonBack_clicked();

    void on_pushButtonLogin_clicked();

private:
    Ui::Login *ui;
    SignUp* signupWindow;
};

#endif // LOGIN_H
