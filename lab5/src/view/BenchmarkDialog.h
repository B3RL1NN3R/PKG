#pragma once
#include <QDialog>
#include <QString>
#include "clipping/Benchmark.h"
class QLabel;
class QTabWidget;
class QPushButton;
class QThread;
class BenchmarkDialog final : public QDialog {
public:
 explicit BenchmarkDialog(QWidget* parent=nullptr);
 ~BenchmarkDialog() override;
 void reject() override;
private:
 void populate();
 QLabel* message_;
 QTabWidget* tabs_;
 QPushButton* close_;
 QThread* worker_=nullptr;
 std::vector<clip::BenchmarkRow> rows_;
 QString error_;
 bool running_=true;
};
