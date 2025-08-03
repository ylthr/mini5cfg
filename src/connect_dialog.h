#pragma once

#include <QDialog>
#include <QTreeWidgetItem>
#include "hid_context.h"

namespace Ui
    { class connect_dialog; }

class connect_dialog final: public QDialog
{
    Q_OBJECT

    public:
        explicit connect_dialog(hid_context* hid);
        ~connect_dialog() override;

    protected:
        auto showEvent(QShowEvent* event) -> void override;

    private slots:
        auto on_open_button_clicked() -> void;
        auto on_refresh_button_clicked() const -> void;
        auto on_device_list_currentItemChanged
            (QTreeWidgetItem* item, QTreeWidgetItem*) const -> void;
        auto on_device_list_itemDoubleClicked
            (QTreeWidgetItem*, int) const -> void;
        auto on_show_all_devices_checkStateChanged
            (const Qt::CheckState& state) -> void;

    private:
        bool _filter;
        hid_context* _hid;
        Ui::connect_dialog* _ui;
};
