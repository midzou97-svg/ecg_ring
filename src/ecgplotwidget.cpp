#include "ecgplotwidget.h"
#include "qcustomplot.h"

#include <QCheckBox>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {
constexpr double kHighPassHz = 0.5;
constexpr double kMinYSpan = 1000.0;
} // namespace

EcgPlotWidget::EcgPlotWidget(QWidget *parent) : QWidget(parent) {
  m_plot = new QCustomPlot(this);
  m_graph = m_plot->addGraph();
  m_graph->setPen(QPen(QColor(0, 150, 0), 1.2));

  m_plot->xAxis->setLabel(tr("Время, с"));
  m_plot->yAxis->setLabel(tr("ЭКГ, отсчёты АЦП"));
  m_plot->xAxis->setRange(0, m_windowSec);
  m_plot->setInteractions(QCP::iNone);

  m_highPass = new QCheckBox(tr("Убрать дрейф изолинии"), this);
  m_highPass->setChecked(true);
  connect(m_highPass, &QCheckBox::toggled, this, &EcgPlotWidget::clear);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(m_highPass);
  layout->addWidget(m_plot, 1);

  m_timer = new QTimer(this);
  m_timer->setInterval(33); // ~30 кадров/с
  connect(m_timer, &QTimer::timeout, this, &EcgPlotWidget::refresh);
  m_timer->start();
}

void EcgPlotWidget::clear() {
  m_graph->data()->clear();
  m_index = 0;
  m_hpInit = false;
  m_hpPrevX = m_hpPrevY = 0.0;
  m_plot->xAxis->setRange(0, m_windowSec);
  m_dirty = true;
}

void EcgPlotWidget::addSample(int raw) {
  double v = raw;

  if (m_highPass->isChecked()) {
    const double dt = 1.0 / m_sampleRate;
    const double rc = 1.0 / (2.0 * M_PI * kHighPassHz);
    m_hpAlpha = rc / (rc + dt);

    if (!m_hpInit) {
      m_hpPrevX = v;
      m_hpPrevY = 0.0;
      m_hpInit = true;
    }
    const double y = m_hpAlpha * (m_hpPrevY + v - m_hpPrevX);
    m_hpPrevX = v;
    m_hpPrevY = y;
    v = y;
  }

  const double t = static_cast<double>(m_index++) / m_sampleRate;
  m_graph->addData(t, v);
  m_dirty = true;
}
void EcgPlotWidget::refresh() {
  if (!m_dirty)
    return;
  m_dirty = false;

  const double t = static_cast<double>(m_index) / m_sampleRate;
  m_graph->data()->removeBefore(t - m_windowSec - 1.0);
  m_plot->xAxis->setRange(t, m_windowSec, Qt::AlignRight);
  m_graph->rescaleValueAxis(false, true);
  m_plot->replot();

  qDebug() << "ECG plot: points" << m_graph->dataCount() << "x"
           << m_plot->xAxis->range().lower << m_plot->xAxis->range().upper
           << "y" << m_plot->yAxis->range().lower
           << m_plot->yAxis->range().upper << "size" << m_plot->size();
}
// void EcgPlotWidget::refresh() {
//   if (!m_dirty)
//     return;
//   m_dirty = false;
//
//   const double t = static_cast<double>(m_index) / m_sampleRate;
//   m_graph->data()->removeBefore(t - m_windowSec - 1.0);
//   m_plot->xAxis->setRange(t, m_windowSec, Qt::AlignRight);
//
//   bool ok = false;
//   const QCPRange r =
//       m_graph->getValueRange(ok, QCP::sdBoth, m_plot->xAxis->range());
//   if (ok) {
//     const double span = std::max(r.size(), kMinYSpan);
//     const double pad = span * 0.1;
//     m_plot->yAxis->setRange(r.center() - span / 2 - pad,
//                             r.center() + span / 2 + pad);
//   }
//   m_plot->replot(QCustomPlot::rpQueuedReplot);
// }