/**
 * @file ecgprotocol.h
 * @brief ECG host protocol command builder and response stream parser.
 * @author Don
 * @date 2026-07-27
 * @version 1.2.0
 */

#pragma once

#include <QByteArray>
#include <QString>
#include <QVector>
#include <QtGlobal>

struct EcgFrame {
    qint16 leadI = 0; /**< Lead I sample. */
    qint16 leadII = 0; /**< Lead II sample. */
    qint16 chestV = 0; /**< Chest V sample. */
    quint8 leadStatus = 0; /**< Lead-off bitmap. */
    quint8 index = 0; /**< Unsolicited ECG packet index. */
};

struct EcgVersionInfo {
    QString bootloaderVersion; /**< Fixed-width bootloader version text. */
    QString appVersion; /**< Fixed-width application version text. */
    QString buildDate; /**< Firmware build date text. */
    QString buildTime; /**< Firmware build time text. */
};

class EcgProtocol {
public:
    /**
     * @brief Append serial bytes and return every complete ECG data frame.
     * @param bytes Newly received serial bytes.
     * @return Decoded ECG samples; other valid responses are queued internally.
     */
    QVector<EcgFrame> feed(const QByteArray &bytes);

    /**
     * @brief Return and clear all version responses decoded by feed().
     * @return Pending version records.
     */
    QVector<EcgVersionInfo> takeVersions();

    /**
     * @brief Build a 12-byte host command packet.
     * @param type Command type: heartbeat, control, or version.
     * @param value ECG control value; zero for other commands.
     * @param index Host message index echoed by the board.
     * @return Complete command including CRC.
     */
    static QByteArray makeCommand(quint8 type, quint8 value, quint8 index);

    /**
     * @brief Build the 0xFD command that switches the board to upgrade mode.
     * @param index Host message index echoed by the board.
     * @return Complete 12-byte command including the 0x332211 marker and CRC.
     */
    static QByteArray makeUpgradeCommand(quint8 index);

    /** @brief Return the number of rejected CRCs. */
    quint64 crcErrors() const { return m_crcErrors; }

    /** @brief Return the number of malformed packets. */
    quint64 formatErrors() const { return m_formatErrors; }

    /**
     * @brief Calculate CRC-16/MODBUS.
     * @param data Bytes included in the CRC.
     * @return CRC value.
     */
    static quint16 crc16(const QByteArray &data);

private:
    QByteArray m_buffer; /**< Incomplete serial response bytes. */
    QVector<EcgVersionInfo> m_versions; /**< Version responses awaiting the UI. */
    quint64 m_crcErrors = 0; /**< Count of complete packets with invalid CRC. */
    quint64 m_formatErrors = 0; /**< Count of discarded format bytes or packets. */
};
