#pragma once
#include <QWidget>

class QCustomPlot;
class QCPGraph;
class QCheckBox;
class QTimer;

class EcgPlotWidget : public QWidget {
  Q_OBJECT
public:
  explicit EcgPlotWidget(QWidget *parent = nullptr);

  void setSampleRate(double hz) { m_sampleRate = hz; }
  void setWindowSeconds(double sec) { m_windowSec = sec; }

public slots:
  void addSample(int raw);
  void clear();

private slots:
  void refresh();

private:
  QCustomPlot *m_plot = nullptr;
  QCPGraph *m_graph = nullptr;
  QCheckBox *m_highPass = nullptr;
  QTimer *m_timer = nullptr;

  double m_sampleRate = 250.0;
  double m_windowSec = 10.0;
  quint64 m_index = 0;
  bool m_dirty = false;

  // однополюсный ФВЧ, убирает дрейф изолинии
  double m_hpAlpha = 0.0;
  double m_hpPrevX = 0.0;
  double m_hpPrevY = 0.0;
  bool m_hpInit = false;
};