#include "ui/UsageChartsWidget.h"

#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QPalette>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>

#include <algorithm>
#include <map>
#include <numeric>
#include <string>
#include <utility>

namespace {

constexpr int CARD_GAP = 16;
constexpr int CARD_PADDING = 16;
const std::vector<QColor> CHART_COLORS{
    QColor("#2563eb"), QColor("#16a34a"), QColor("#f59e0b"),
    QColor("#dc2626"), QColor("#7c3aed"), QColor("#0891b2"),
    QColor("#db2777"), QColor("#4b5563")
};

// Receives a filesystem path and returns it converted to a Qt display string.
QString pathToQString(const std::filesystem::path& path)
{
#ifdef _WIN32
    return QString::fromStdWString(path.wstring());
#else
    return QString::fromStdString(path.string());
#endif
}

// Receives a byte count and returns a human-readable B/KB/MB/GB/TB string.
QString formatBytes(std::uint64_t bytes)
{
    static const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    double size = static_cast<double>(bytes);
    int unit = 0;
    while (size >= 1024.0 && unit < 4) {
        size /= 1024.0;
        ++unit;
    }
    return QStringLiteral("%1 %2").arg(size, 0, 'f', unit == 0 ? 0 : 1)
        .arg(QString::fromLatin1(units[unit]));
}

using NamedSize = std::pair<QString, std::uint64_t>;

// Receives grouped names and sizes, sorts them by size, and returns the largest requested subset.
std::vector<NamedSize> collectSizes(
    const std::map<QString, std::uint64_t>& totals,
    std::size_t maximumItems)
{
    std::vector<NamedSize> result;
    result.reserve(totals.size());
    for (const auto& [name, size] : totals) {
        result.emplace_back(name, size);
    }
    std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
        return left.second > right.second;
    });
    if (result.size() > maximumItems) {
        result.resize(maximumItems);
    }
    return result;
}

// Receives a card area and title, and paints the corresponding chart panel.
void drawCard(QPainter& painter, const QRect& rect, const QString& title)
{
    painter.setPen(QPen(QColor("#e5e7eb"), 1));
    painter.setBrush(Qt::white);
    painter.drawRoundedRect(rect, 12, 12);
    painter.setPen(QColor("#111827"));
    painter.setFont(QFont(QStringLiteral("Segoe UI"), 11, QFont::DemiBold));
    painter.drawText(rect.adjusted(CARD_PADDING, 8, -CARD_PADDING, 0),
                     Qt::AlignLeft | Qt::AlignTop,
                     title);
}

// Receives a chart area and named values, then paints labeled horizontal bars or an empty state.
void drawHorizontalBars(QPainter& painter,
                        const QRect& area,
                        const std::vector<NamedSize>& values)
{
    if (values.empty()) {
        painter.setPen(QColor("#6b7280"));
        painter.drawText(area, Qt::AlignCenter, "No scan data");
        return;
    }

    const std::uint64_t maxValue = std::max_element(
        values.begin(), values.end(), [](const auto& left, const auto& right) {
            return left.second < right.second;
        })->second;
    const int rowHeight = std::max(32, area.height() / static_cast<int>(values.size()));

    for (std::size_t index = 0; index < values.size(); ++index) {
        const int y = area.top() + static_cast<int>(index) * rowHeight;
        const QRect labelRect(area.left(), y, area.width(), 18);
        painter.setPen(QColor("#374151"));
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8));
        painter.drawText(labelRect, Qt::AlignLeft | Qt::AlignVCenter,
                         QFontMetrics(painter.font()).elidedText(
                             values[index].first, Qt::ElideMiddle,
                             std::max(80, area.width() - 100)));

        const QRect barRect(area.left(), y + 20, area.width() - 82, 10);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#e5e7eb"));
        painter.drawRoundedRect(barRect, 5, 5);
        QRect valueRect = barRect;
        valueRect.setWidth(maxValue == 0 ? 0 : static_cast<int>(
            static_cast<double>(barRect.width()) * values[index].second /
            static_cast<double>(maxValue)));
        painter.setBrush(CHART_COLORS[index % CHART_COLORS.size()]);
        painter.drawRoundedRect(valueRect, 5, 5);

        painter.setPen(QColor("#6b7280"));
        painter.drawText(QRect(area.right() - 76, y + 15, 76, 20),
                         Qt::AlignRight | Qt::AlignVCenter,
                         formatBytes(values[index].second));
    }
}

} // namespace

// Receives an optional Qt parent and creates an expanding visualization widget.
UsageChartsWidget::UsageChartsWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(940, 470);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAutoFillBackground(true);
    QPalette widgetPalette = palette();
    widgetPalette.setColor(QPalette::Window, QColor("#f3f4f6"));
    setPalette(widgetPalette);
}

// Receives the latest scan records and stores and redraws their chart aggregates.
void UsageChartsWidget::setRecords(
    const std::vector<DiskGuard::FileRecord>& records)
{
    records_ = records;
    update();
}

// Receives a paint event and renders type, largest-file, and folder-usage charts.
void UsageChartsWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int cardWidth = (width() - CARD_GAP * 4) / 3;
    const QRect typeCard(CARD_GAP, CARD_GAP, cardWidth, height() - CARD_GAP * 2);
    const QRect largestCard(CARD_GAP * 2 + cardWidth, CARD_GAP,
                            cardWidth, height() - CARD_GAP * 2);
    const QRect folderCard(CARD_GAP * 3 + cardWidth * 2, CARD_GAP,
                           cardWidth, height() - CARD_GAP * 2);
    drawCard(painter, typeCard, "Large files by type");
    drawCard(painter, largestCard, "Largest files");
    drawCard(painter, folderCard, "Folders containing large files");

    std::map<QString, std::uint64_t> typeTotals;
    std::map<QString, std::uint64_t> folderTotals;
    std::vector<NamedSize> largest;
    largest.reserve(records_.size());
    for (const auto& record : records_) {
        const QString type = record.fileType.empty()
            ? QStringLiteral("Unknown")
            : QString::fromStdString(record.fileType);
        typeTotals[type] += record.sizeBytes;
        const auto parent = record.path.parent_path();
        const QString folder = parent.empty()
            ? QStringLiteral("Unknown folder")
            : pathToQString(parent);
        folderTotals[folder] += record.sizeBytes;
        largest.emplace_back(pathToQString(record.path.filename()), record.sizeBytes);
    }
    std::sort(largest.begin(), largest.end(), [](const auto& left, const auto& right) {
        return left.second > right.second;
    });
    if (largest.size() > 8) {
        largest.resize(8);
    }

    const std::vector<NamedSize> types = collectSizes(typeTotals, 8);
    const QRect pieArea = typeCard.adjusted(CARD_PADDING, 44, -CARD_PADDING, -CARD_PADDING);
    const int diameter = std::min(pieArea.width() - 30, pieArea.height() - 145);
    if (!types.empty() && diameter > 20) {
        const QRect pieRect(pieArea.center().x() - diameter / 2,
                            pieArea.top() + 4, diameter, diameter);
        const std::uint64_t total = std::accumulate(
            types.begin(), types.end(), std::uint64_t{0},
            [](std::uint64_t sum, const NamedSize& item) { return sum + item.second; });
        int startAngle = 0;
        for (std::size_t index = 0; index < types.size(); ++index) {
            const int spanAngle = index + 1 == types.size()
                ? 5760 - startAngle
                : static_cast<int>(5760.0 * types[index].second /
                                   static_cast<double>(total));
            painter.setBrush(CHART_COLORS[index % CHART_COLORS.size()]);
            painter.setPen(Qt::white);
            painter.drawPie(pieRect, startAngle, spanAngle);
            startAngle += spanAngle;
        }

        int legendY = pieRect.bottom() + 18;
        painter.setFont(QFont(QStringLiteral("Segoe UI"), 8));
        for (std::size_t index = 0; index < types.size(); ++index) {
            const int column = static_cast<int>(index % 2);
            const int row = static_cast<int>(index / 2);
            const int x = pieArea.left() + column * (pieArea.width() / 2);
            legendY = pieRect.bottom() + 18 + row * 22;
            painter.setPen(Qt::NoPen);
            painter.setBrush(CHART_COLORS[index % CHART_COLORS.size()]);
            painter.drawEllipse(QPoint(x + 5, legendY + 7), 5, 5);
            painter.setPen(QColor("#374151"));
            const QString label = QStringLiteral("%1 (%2)")
                .arg(types[index].first, formatBytes(types[index].second));
            painter.drawText(QRect(x + 15, legendY, pieArea.width() / 2 - 18, 16),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetrics(painter.font()).elidedText(
                                 label, Qt::ElideRight, pieArea.width() / 2 - 18));
        }
    } else {
        painter.setPen(QColor("#6b7280"));
        painter.drawText(pieArea, Qt::AlignCenter, "No scan data");
    }

    const QRect largestArea = largestCard.adjusted(
        CARD_PADDING, 48, -CARD_PADDING, -CARD_PADDING);
    drawHorizontalBars(painter, largestArea, largest);

    const auto folders = collectSizes(folderTotals, 8);
    const QRect folderArea = folderCard.adjusted(
        CARD_PADDING, 48, -CARD_PADDING, -CARD_PADDING);
    drawHorizontalBars(painter, folderArea, folders);
}
