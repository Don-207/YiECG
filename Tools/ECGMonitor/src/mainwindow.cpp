/**
 * @file mainwindow.cpp
 * @brief ECG monitor UI, serial commands, plotting, and version display.
 * @author Don
 * @date 2026-07-27
 * @version 1.1.0
 */

#include "mainwindow.h"
#include "ecgplot.h"

#include <QComboBox>
#include <QDateTime>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QSlider>
#include <QTextStream>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), m_serial(new QSerialPort(this))
{
    setWindowTitle(tr("ECG 5导联监护工具"));
    resize(1200, 760);
    auto *central = new QWidget;
    auto *root = new QVBoxLayout(central);
    auto *bar = new QHBoxLayout;
    m_portBox = new QComboBox;
    auto *refresh = new QPushButton(tr("刷新"));
    m_connectButton = new QPushButton(tr("连接"));
    m_versionButton = new QPushButton(tr("读取版本"));
    m_versionButton->setEnabled(false);
    m_recordButton = new QPushButton(tr("开始记录"));
    m_recordButton->setEnabled(false);
    m_connectionLabel = new QLabel(tr("● 未连接"));
    m_bpmLabel = new QLabel(tr("BPM  --"));
    m_bpmLabel->setStyleSheet("font-size:24px;font-weight:700;color:#42e6a4");
    m_leadsLabel = new QLabel(tr("导联：--"));
    m_statsLabel = new QLabel(tr("帧 0  丢帧 0  CRC 0"));
    auto *gain = new QSlider(Qt::Horizontal);
    gain->setRange(1, 20); gain->setValue(10); gain->setMaximumWidth(130);
    bar->addWidget(new QLabel(tr("串口")));
    bar->addWidget(m_portBox);
    bar->addWidget(refresh);
    bar->addWidget(m_connectButton);
    bar->addWidget(m_versionButton);
    bar->addWidget(m_recordButton);
    bar->addSpacing(20);
    bar->addWidget(new QLabel(tr("增益")));
    bar->addWidget(gain);
    bar->addStretch();
    bar->addWidget(m_connectionLabel);
    bar->addWidget(m_bpmLabel);
    root->addLayout(bar);
    m_plot = new EcgPlot;
    root->addWidget(m_plot, 1);
    auto *status = new QHBoxLayout;
    status->addWidget(m_leadsLabel);
    status->addStretch();
    status->addWidget(m_statsLabel);
    root->addLayout(status);
    setCentralWidget(central);

    setStyleSheet("QMainWindow,QWidget{background:#0b2028;color:#d7e8e9}"
                  "QPushButton,QComboBox{background:#173640;border:1px solid #38616a;"
                  "padding:6px;border-radius:3px} QPushButton:disabled{color:#6e8589}");
    connect(refresh, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    connect(m_versionButton, &QPushButton::clicked, this, &MainWindow::queryVersion);
    connect(m_recordButton, &QPushButton::clicked, this, &MainWindow::toggleRecording);
    connect(m_serial, &QSerialPort::readyRead, this, &MainWindow::readSerial);
    connect(m_serial, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError e) {
        if (e != QSerialPort::NoError) serialError();
    });
    connect(gain, &QSlider::valueChanged, this, [this](int v) { m_plot->setGain(v / 10.0); });
    refreshPorts();
}

MainWindow::~MainWindow() { if (m_recordFile.isOpen()) m_recordFile.close(); }

void MainWindow::refreshPorts()
{
    const QString selected = m_portBox->currentData().toString();
    m_portBox->clear();
    for (const auto &port : QSerialPortInfo::availablePorts()) {
        m_portBox->addItem(QString("%1  %2").arg(port.portName(), port.description()), port.portName());
        if (port.portName() == selected) m_portBox->setCurrentIndex(m_portBox->count() - 1);
    }
}

void MainWindow::toggleConnection()
{
    if (m_serial->isOpen()) {
        sendControl(false);
        m_serial->waitForBytesWritten(100);
        m_serial->close();
        setConnectedUi(false);
        return;
    }
    m_serial->setPortName(m_portBox->currentData().toString());
    m_serial->setBaudRate(115200);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);
    if (!m_serial->open(QIODevice::ReadWrite)) {
        QMessageBox::warning(this, tr("串口"), m_serial->errorString());
        return;
    }
    m_frames = m_dropped = 0; m_lastIndex = -1; m_filterReady = false;
    m_heartRate.reset(); m_plot->clear();
    setConnectedUi(true);
    sendControl(true);
}

void MainWindow::setConnectedUi(bool connected)
{
    m_portBox->setEnabled(!connected);
    m_connectButton->setText(connected ? tr("断开") : tr("连接"));
    m_versionButton->setEnabled(connected);
    m_recordButton->setEnabled(connected);
    m_connectionLabel->setText(connected ? tr("● 已连接 115200 8N1") : tr("● 未连接"));
    m_connectionLabel->setStyleSheet(connected ? "color:#42e6a4" : "color:#ff8b6a");
    if (!connected && m_recordFile.isOpen()) toggleRecording();
}

void MainWindow::readSerial()
{
    const auto frames = m_protocol.feed(m_serial->readAll());
    for (const auto &frame : frames) processFrame(frame);
    const auto versions = m_protocol.takeVersions();
    for (const auto &version : versions) showVersion(version);
}

void MainWindow::sendControl(bool enabled)
{
    const QByteArray command = EcgProtocol::makeCommand(
        0x01U, enabled ? 0x01U : 0x00U, m_commandIndex++);
    if (m_serial->write(command) != command.size())
        QMessageBox::warning(this, tr("ECG 控制"), tr("ECG 控制命令发送失败"));
}

void MainWindow::queryVersion()
{
    const QByteArray command = EcgProtocol::makeCommand(0xFFU, 0x00U,
                                                         m_commandIndex++);
    if (m_serial->write(command) != command.size())
        QMessageBox::warning(this, tr("版本查询"), tr("版本查询命令发送失败"));
}

void MainWindow::showVersion(const EcgVersionInfo &version)
{
    QMessageBox::information(
        this,
        tr("ECG 版本信息"),
        tr("Bootloader：%1\n应用程序：%2\n编译日期：%3\n编译时间：%4")
            .arg(version.bootloaderVersion,
                 version.appVersion,
                 version.buildDate,
                 version.buildTime));
}

void MainWindow::processFrame(const EcgFrame &f)
{
    if (m_lastIndex >= 0) {
        const int expected = (m_lastIndex + 1) & 0xFF;
        m_dropped += quint64((int(f.index) - expected + 256) & 0xFF);
    }
    m_lastIndex = f.index; ++m_frames;
    const std::array<double, 3> raw{double(f.leadI), double(f.leadII),
                                     double(f.chestV)};
    std::array<double, 3> filtered{};
    if (!m_filterReady) {
        m_previousRaw = raw;
        m_baseline = raw;
        m_filterReady = true;
    }
    for (int channel = 0; channel < 3; ++channel) {
        // At 100 SPS, a two-sample moving average has an exact zero at 50 Hz.
        const double notch50 = (raw[channel] + m_previousRaw[channel]) * 0.5;
        m_previousRaw[channel] = raw[channel];
        m_baseline[channel] += 0.002 * (notch50 - m_baseline[channel]);
        filtered[channel] = notch50 - m_baseline[channel];
    }
    const double i = filtered[0], ii = filtered[1], v = filtered[2];
    const QVector<double> leads{i, ii, ii - i, -(i + ii) / 2.0,
                                i - ii / 2.0, ii - i / 2.0, v};
    m_plot->addSample(leads);
    updateLeadStatus(f.leadStatus);
    const int bpm = (f.leadStatus & 0x07) ? 0 : m_heartRate.addSample(ii);
    m_bpmLabel->setText(bpm ? tr("BPM  %1").arg(bpm) : tr("BPM  --"));
    m_statsLabel->setText(tr("帧 %1  丢帧 %2  CRC %3  格式 %4")
        .arg(m_frames).arg(m_dropped).arg(m_protocol.crcErrors()).arg(m_protocol.formatErrors()));

    if (m_recordFile.isOpen()) {
        QTextStream out(&m_recordFile);
        out << QDateTime::currentDateTime().toString(Qt::ISODateWithMs) << ',' << f.index;
        for (double value : leads) out << ',' << value;
        out << ',' << int(f.leadStatus) << ',' << bpm << '\n';
    }
}

void MainWindow::updateLeadStatus(quint8 status)
{
    QStringList off;
    if (status & 0x01) off << "RA";
    if (status & 0x02) off << "LA";
    if (status & 0x04) off << "LL";
    if (status & 0x08) off << "V";
    if (status & 0x10) off << "RL";
    m_leadsLabel->setText(off.isEmpty() ? tr("导联：全部连接") : tr("导联脱落：%1").arg(off.join(", ")));
    m_leadsLabel->setStyleSheet(off.isEmpty() ? "color:#42e6a4" : "color:#ff8b6a;font-weight:700");
}

void MainWindow::toggleRecording()
{
    if (m_recordFile.isOpen()) {
        m_recordFile.close(); m_recordButton->setText(tr("开始记录")); return;
    }
    const QString name = QFileDialog::getSaveFileName(this, tr("保存 ECG 数据"),
        QString("ECG_%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss")), "CSV (*.csv)");
    if (name.isEmpty()) return;
    m_recordFile.setFileName(name);
    if (!m_recordFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, tr("记录"), m_recordFile.errorString()); return;
    }
    QTextStream(&m_recordFile) << "time,index,I,II,III,aVR,aVL,aVF,V,lead_status,bpm\n";
    m_recordButton->setText(tr("停止记录"));
}

void MainWindow::serialError()
{
    if (m_serial->error() == QSerialPort::ResourceError) {
        const QString error = m_serial->errorString();
        m_serial->close(); setConnectedUi(false);
        QMessageBox::warning(this, tr("串口已断开"), error);
    }
}
