/**
 * @file mainwindow.h
 * @brief ECG monitor main window and serial-device workflow.
 * @author Don
 * @date 2026-07-27
 * @version 1.1.0
 */

#pragma once

#include "ecgprotocol.h"
#include "heartrate.h"
#include <QFile>
#include <QMainWindow>
#include <array>

class QComboBox;
class QLabel;
class QPushButton;
class QSerialPort;
class EcgPlot;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void refreshPorts();
    void toggleConnection();
    void readSerial();
    void queryVersion();
    void toggleRecording();
    void serialError();

private:
    void sendControl(bool enabled);
    void processFrame(const EcgFrame &frame);
    void showVersion(const EcgVersionInfo &version);
    void updateLeadStatus(quint8 status);
    void setConnectedUi(bool connected);

    QSerialPort *m_serial;
    QComboBox *m_portBox;
    QPushButton *m_connectButton;
    QPushButton *m_versionButton;
    QPushButton *m_recordButton;
    QLabel *m_connectionLabel;
    QLabel *m_bpmLabel;
    QLabel *m_leadsLabel;
    QLabel *m_statsLabel;
    EcgPlot *m_plot;
    EcgProtocol m_protocol;
    HeartRateDetector m_heartRate;
    QFile m_recordFile;
    quint64 m_frames = 0;
    quint64 m_dropped = 0;
    int m_lastIndex = -1;
    quint8 m_commandIndex = 0;
    bool m_filterReady = false;
    std::array<double, 3> m_previousRaw{};
    std::array<double, 3> m_baseline{};
};
