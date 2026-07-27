#pragma once

#include <QVector>
#include <QWidget>

class EcgPlot : public QWidget {
    Q_OBJECT
public:
    explicit EcgPlot(QWidget *parent = nullptr);
    void addSample(const QVector<double> &values);
    void clear();
    void setGain(double gain);
    void setSeconds(int seconds);

protected:
    void paintEvent(QPaintEvent *) override;

private:
    QVector<QVector<double>> m_channels;
    const QStringList m_names{"I", "II", "III", "aVR", "aVL", "aVF", "V"};
    double m_gain = 1.0;
    int m_seconds = 8;
};
