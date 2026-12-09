#pragma once

#include "core/models/FileRecord.h"

#include <QWidget>

#include <vector>

class UsageChartsWidget : public QWidget {
public:
    // Receives an optional parent and creates the visualization widget.
    explicit UsageChartsWidget(QWidget* parent = nullptr);
    // Receives records and stores an updated chart data set.
    void setRecords(const std::vector<DiskGuard::FileRecord>& records);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<DiskGuard::FileRecord> records_;
};
