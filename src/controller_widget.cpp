#include <QPainter>
#include <QMouseEvent>
#include "controller_widget.h"

auto constexpr base_width = 800;
auto constexpr base_height = 400;

controller_widget::controller_widget(QWidget* parent):
    QWidget { parent }
{
    auto constexpr top_row = std::array { 7, 8, 9, 10 };
    auto constexpr middle_row = std::array { 1, 3, 5 };
    auto constexpr bottom_row = std::array { 0, 2, 4, 6 };

    _btn_color.resize(11);

    for (auto i = 0; i < 4; ++i)
    {
        auto rect = QRectF(450 + i * 80, 50, 55, 55);
        _btn_zones.emplace_back(rect, top_row[i]);
    }

    for (auto i = 0; i < 3; ++i)
    {
        auto rect = QRectF(490 + i * 80, 160, 60, 85);
        _btn_zones.emplace_back(rect, middle_row[i]);
    }

    for (auto i = 0; i < 4; ++i)
    {
        auto rect = QRectF(450 + i * 80, 265, 60, 85);
        _btn_zones.emplace_back(rect, bottom_row[i]);
    }
}

auto controller_widget::set_turntable_value(const std::uint8_t value) -> void
    { _turntable = qBound<std::uint8_t>(0, value, 255); }

auto controller_widget::set_button_color
    (const std::uint8_t index, const QColor& color) -> void
{
    if (index < 0 || index >= _btn_color.size())
        return;

    _btn_color[index] = color;
}

auto controller_widget::paintEvent(QPaintEvent*) -> void
{
    auto painter = QPainter { this };
    painter.setRenderHint(QPainter::Antialiasing);

    auto const scale = qMin(
        width() / static_cast<float>(base_width),
        height() / static_cast<float>(base_height)
    );

    painter.scale(scale, scale);
    painter.translate(
        (width() / scale - base_width) / 2.0f,
        (height() / scale - base_height) / 2.0f
    );

    draw_turntable(painter);
    draw_buttons(painter);
}

auto controller_widget::mousePressEvent(QMouseEvent* event) -> void
{
    auto const scale = qMin(
        width() / static_cast<float>(base_width),
        height() / static_cast<float>(base_height)
    );

    auto const x = (width() / scale - base_width) / 2.0f;
    auto const y = (height() / scale - base_height) / 2.0f;
    auto const pos = event->position() / scale - QPointF { x, y };

    auto const zone = std::find_if(_btn_zones.begin(), _btn_zones.end(),
        [&pos] (auto&& i) { return i.first.contains(pos); });

    if (zone == _btn_zones.end())
        return;

    emit on_button_clicked(zone->second);
}

auto controller_widget::draw_turntable(QPainter& painter) const -> void
{
    auto constexpr frame = QRectF { 20, 20, 360, 360 };
    auto constexpr emblem = QRectF
        { frame.center().x() - 60, frame.center().y() - 60, 120, 120 };

    painter.setBrush(0xF0F0F0);
    painter.setPen({ QColor { 0xAAAAAA }, 4 });
    painter.drawEllipse(frame);

    auto constexpr radius = frame.width() / 2.0f;
    auto constexpr center = frame.center();

    auto const angle = 360.0f * _turntable / 256.0f;
    auto const radians = qDegreesToRadians(angle - 90);
    auto const end = center + QPointF { qCos(radians), qSin(radians) } * radius;

    painter.setPen({ Qt::lightGray, 4 });
    painter.drawLine(center, end);

    painter.setBrush(0xEEEEEE);
    painter.setPen({ Qt::gray, 4 });
    painter.drawEllipse(emblem);
}

auto controller_widget::draw_buttons(QPainter& painter) -> void
{
    auto constexpr frame = QRectF { 420, 20, 360, 360 };

    painter.setBrush(0xF0F0F0);
    painter.setPen({ QColor { 0xAAAAAA }, 4 });
    painter.drawRoundedRect(frame, 20, 20);

    for (auto const& [rect, index]: _btn_zones)
    {
        painter.setBrush(_btn_color[index]);
        painter.setPen({ Qt::darkGray, 2 });
        painter.drawRoundedRect(rect, 10, 10);
    }
}
