#include "reconnect_dialog.h"
#include "ui_reconnect_dialog.h"

reconnect_dialog::reconnect_dialog(QWidget* parent, hid_context* hid, const std::wstring& serial):
    QDialog { parent }, _serial { serial }, _hid { hid }, _ui { new Ui::reconnect_dialog }
{
    _ui->setupUi(this);

    connect(&_poll, &QTimer::timeout, this, [this]
    {
        if (!_hid->open(this, _serial, true))
            return _poll.start(100);

        _hid->start();

        accept();
    });

    _poll.setSingleShot(true);
    _poll.start(0);
}

reconnect_dialog::~reconnect_dialog()
    { delete _ui; }

auto reconnect_dialog::on_buttons_rejected() -> void
    { return reject(); }
