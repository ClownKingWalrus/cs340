#include "createprofile.h"
#include "ui_createprofile.h"

// Set up the profile window.
CreateProfile::CreateProfile(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::CreateProfile)
{
    ui->setupUi(this);
}

// Release the profile UI wrapper.
CreateProfile::~CreateProfile()
{
    delete ui;
}
