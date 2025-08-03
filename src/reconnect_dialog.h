#pragma once

#include <QTimer>
#include <QDialog>
#include "hid_context.h"

namespace Ui
    { class reconnect_dialog; }

class reconnect_dialog final: public QDialog
{
    Q_OBJECT

    public:
        reconnect_dialog(QWidget* parent, hid_context* hid, const std::wstring& serial);
        ~reconnect_dialog() override;

    private slots:
        auto on_buttons_rejected() -> void;

    private:
        QTimer _poll;
        hid_context* _hid;
        std::wstring _serial;
        Ui::reconnect_dialog* _ui;
};
