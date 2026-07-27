#pragma once

#include <QQueue>

class HeartRateDetector {
public:
    int addSample(double value);
    void reset();

private:
    qint64 m_sample = 0;
    double m_previous = 0;
    double m_baseline = 0;
    double m_envelope = 1;
    qint64 m_lastBeat = -1000;
    QQueue<int> m_intervals;
};
