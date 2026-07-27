#include "ecgplot.h"
#include <QPainter>
#include <QPainterPath>

namespace { constexpr int SampleRate = 100; }

EcgPlot::EcgPlot(QWidget *parent) : QWidget(parent), m_channels(7)
{
    setMinimumSize(760, 500);
    setAutoFillBackground(false);
}

void EcgPlot::addSample(const QVector<double> &values)
{
    const int capacity = m_seconds * SampleRate;
    for (int channel = 0; channel < m_channels.size() && channel < values.size(); ++channel) {
        m_channels[channel].push_back(values[channel]);
        if (m_channels[channel].size() > capacity)
            m_channels[channel].remove(0, m_channels[channel].size() - capacity);
    }
    update();
}

void EcgPlot::clear() { for (auto &channel : m_channels) channel.clear(); update(); }
void EcgPlot::setGain(double gain) { m_gain = gain; update(); }
void EcgPlot::setSeconds(int seconds) { m_seconds = seconds; clear(); }

void EcgPlot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#07151b"));
    p.setRenderHint(QPainter::Antialiasing);

    const int left = 48;
    const double rowHeight = height() / 7.0;
    p.setPen(QPen(QColor(24, 62, 67), 1));
    for (int x = left; x < width(); x += 20) p.drawLine(x, 0, x, height());
    for (int y = 0; y < height(); y += 20) p.drawLine(left, y, width(), y);

    const QColor colors[] = {"#42e6a4","#49bfff","#f3ce5d","#e77cff","#ff8b6a","#74e2e8","#b4ed72"};
    for (int c = 0; c < 7; ++c) {
        const double center = (c + 0.5) * rowHeight;
        p.setPen(QPen(QColor(50, 88, 92), 1));
        p.drawLine(left, qRound(center), width(), qRound(center));
        p.setPen(QPen(colors[c], 1.5));
        p.drawText(8, qRound(center + 5), m_names[c]);
        const auto &samples = m_channels[c];
        if (samples.size() < 2) continue;
        QPainterPath path;
        const double dx = double(width() - left) / qMax(1, m_seconds * SampleRate - 1);
        const int pad = m_seconds * SampleRate - samples.size();
        const double scale = rowHeight * 0.02 * m_gain;
        path.moveTo(left + pad * dx, center - samples[0] * scale);
        for (int i = 1; i < samples.size(); ++i)
            path.lineTo(left + (pad + i) * dx, center - samples[i] * scale);
        p.drawPath(path);
    }
}
