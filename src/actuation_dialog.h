#pragma once

#include <QDialog>
#include "hid_context.h"

namespace Ui
    { class actuation_dialog; }

class actuation_dialog final: public QDialog
{
    Q_OBJECT

    public:
        actuation_dialog(QWidget* parent, hid_context* hid);
        ~actuation_dialog() override;

    private:
        hid_context* _hid;
        Ui::actuation_dialog *_ui;
};