#ifndef LOGIN_H
#define LOGIN_H

#include <QMainWindow>
namespace Ui {
class Login;
}
class SignUp;
class MainWindow;

class Login : public QMainWindow
{
    Q_OBJECT
public:

    explicit Login(SignUp* signupWindow);
    // explicit Login(QWidget *parent = nullptr);
    ~Login();

private slots:
    //clear the password and return to signup
    void on_pushButtonBack_clicked();
    //sign in and open the user's mail window
    void on_pushButtonLogin_clicked();

private:
    Ui::Login *ui;
    SignUp* signupWindow;
    MainWindow* mainWindow = nullptr;
};

#endif // LOGIN_H
