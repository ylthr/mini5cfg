#include "actuation_dialog.h"
#include "ui_actuation_dialog.h"

actuation_dialog::actuation_dialog(QWidget* parent, hid_context* hid):
    QDialog { parent }, _hid { hid }, _ui { new Ui::actuation_dialog }
{
    _ui->setupUi(this);
}

actuation_dialog::~actuation_dialog()
    { delete _ui; }
