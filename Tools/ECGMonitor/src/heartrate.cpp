#include "heartrate.h"
#include <algorithm>
#include <cmath>

namespace { constexpr int SampleRate = 100; }

void HeartRateDetector::reset()
{
    m_sample = 0; m_previous = 0; m_baseline = 0; m_envelope = 1;
    m_lastBeat = -1000; m_intervals.clear();
}

int HeartRateDetector::addSample(double value)
{
    // Baseline removal followed by derivative-energy adaptive thresholding.
    m_baseline += 0.01 * (value - m_baseline);
    const double highPass = value - m_baseline;
    const double derivative = highPass - m_previous;
    m_previous = highPass;
    const double energy = derivative * derivative;
    m_envelope = 0.98 * m_envelope + 0.02 * energy;

    const bool refractoryDone = (m_sample - m_lastBeat) > (SampleRate * 30 / 100);
    if (m_sample > SampleRate * 2 && refractoryDone && energy > std::max(25.0, m_envelope * 5.0)) {
        if (m_lastBeat >= 0) {
            const int interval = int(m_sample - m_lastBeat);
            if (interval >= SampleRate * 30 / 200 && interval <= SampleRate * 60 / 30) {
                m_intervals.enqueue(interval);
                while (m_intervals.size() > 8)
                    m_intervals.dequeue();
            }
        }
        m_lastBeat = m_sample;
    }
    ++m_sample;

    if (m_intervals.size() < 2 || (m_sample - m_lastBeat) > SampleRate * 3)
        return 0;
    QList<int> sorted = m_intervals;
    std::sort(sorted.begin(), sorted.end());
    return qRound(60.0 * SampleRate / sorted[sorted.size() / 2]);
}
