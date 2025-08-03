#pragma once

#include <QWidget>

class controller_widget final: public QWidget
{
    Q_OBJECT

    public:
        explicit controller_widget(QWidget* parent = nullptr);

        auto set_turntable_value(std::uint8_t value) -> void;
        auto set_button_color(std::uint8_t index, const QColor& color) -> void;

    signals:
        auto on_button_clicked(std::uint8_t index) -> void;

    protected:
        auto paintEvent(QPaintEvent* event) -> void override;
        auto mousePressEvent(QMouseEvent* event) -> void override;

    private:
        auto draw_turntable(QPainter& painter) const -> void;
        auto draw_buttons(QPainter& painter) -> void;

        std::uint8_t _turntable {};
        std::vector<QColor> _btn_color {};
        std::vector<std::pair<QRectF, std::uint8_t>> _btn_zones {};
};