#include <QMessageBox>
#include <QApplication>
#include <QStyleFactory>

#include "hid_context.h"
#include "main_window.h"
#include "connect_dialog.h"

auto main(int argc, char *argv[]) -> int try
{
    auto hid = hid_context {};
    auto app = QApplication { argc, argv };

    if (QApplication::platformName() == "windows")
        QApplication::setStyle(QStyleFactory::create("WindowsVista"));

    auto connect = connect_dialog { &hid };
    auto config = main_window { &hid };

    if (connect.exec() != QDialog::Accepted)
        return EXIT_FAILURE;

    config.show();

    return QApplication::exec();
}
catch (std::runtime_error const& e)
{
    QMessageBox::critical(nullptr, "Initialization error", e.what());
    return EXIT_FAILURE;
}