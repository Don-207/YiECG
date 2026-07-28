/**
 * @file ecgprotocol.cpp
 * @brief ECG host protocol command builder and response stream parser.
 * @author Don
 * @date 2026-07-27
 * @version 1.2.0
 */

#include "ecgprotocol.h"

namespace {
constexpr int CommandLength = 12; /**< Complete host command length. */
constexpr int EcgFrameLength = 16; /**< Complete ECG data response length. */
constexpr int VersionFrameLength = 44; /**< Fields through byte 41 plus two-byte CRC. */
constexpr quint8 ResponseHead = 0x84; /**< ECG slave-to-host message header. */
constexpr quint8 EcgDataType = 0x02; /**< Unsolicited ECG response type. */
constexpr quint8 VersionType = 0xFF; /**< Version query response type. */
constexpr quint8 UpgradeType = 0xFD; /**< Upgrade-mode entry command and response. */

/**
 * @brief Decode a protocol little-endian 16-bit value.
 * @param p Address of two input bytes.
 * @return Decoded value.
 */
quint16 le16(const char *p)
{
    return quint16(quint8(p[0])) | (quint16(quint8(p[1])) << 8);
}

/**
 * @brief Append a little-endian 16-bit value.
 * @param data Destination byte array.
 * @param value Value to append.
 */
void appendLe16(QByteArray &data, quint16 value)
{
    data.append(char(value & 0xFFU));
    data.append(char(value >> 8));
}

/**
 * @brief Decode one fixed-width, space-padded protocol string.
 * @param packet Complete response packet.
 * @param offset First field byte.
 * @param length Field width.
 * @return Trimmed text.
 */
QString fixedText(const QByteArray &packet, int offset, int length)
{
    return QString::fromLatin1(packet.constData() + offset, length).trimmed();
}
}

quint16 EcgProtocol::crc16(const QByteArray &data)
{
    quint16 crc = 0xFFFF;
    for (const char raw : data) {
        crc ^= quint8(raw);
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 1) ? quint16((crc >> 1) ^ 0xA001) : quint16(crc >> 1);
    }
    return crc;
}

QVector<EcgFrame> EcgProtocol::feed(const QByteArray &bytes)
{
    m_buffer.append(bytes);
    QVector<EcgFrame> result; /**< ECG samples decoded during this call. */
    const QByteArray sync("\xAA\x55", 2); /**< Common packet synchronization bytes. */

    while (true) {
        const int header = m_buffer.indexOf(sync); /**< First possible packet boundary. */
        if (header < 0) {
            if (!m_buffer.isEmpty() && quint8(m_buffer.back()) == 0xAA)
                m_buffer = m_buffer.right(1);
            else
                m_buffer.clear();
            break;
        }
        if (header > 0) {
            m_formatErrors += quint64(header);
            m_buffer.remove(0, header);
        }
        if (m_buffer.size() < 4)
            break;
        const int length = le16(m_buffer.constData() + 2); /**< Declared complete length. */
        if (length < CommandLength || length > VersionFrameLength) {
            ++m_formatErrors;
            m_buffer.remove(0, 1);
            continue;
        }
        if (m_buffer.size() < length)
            break;

        const QByteArray packet = m_buffer.left(length); /**< Complete candidate response. */
        const quint16 expected = le16(packet.constData() + length - 2); /**< Received CRC. */
        if (crc16(packet.left(length - 2)) != expected) {
            ++m_crcErrors;
            m_buffer.remove(0, 1);
            continue;
        }
        if (quint8(packet[4]) != ResponseHead) {
            ++m_formatErrors;
            m_buffer.remove(0, length);
            continue;
        }

        const quint8 type = quint8(packet[6]); /**< Response payload type. */
        if ((type == EcgDataType) && (length == EcgFrameLength)) {
            EcgFrame frame; /**< Decoded ECG response. */
            frame.index = quint8(packet[5]);
            frame.leadI = qint16(le16(packet.constData() + 7));
            frame.leadII = qint16(le16(packet.constData() + 9));
            frame.chestV = qint16(le16(packet.constData() + 11));
            frame.leadStatus = quint8(packet[13]);
            result.push_back(frame);
        } else if ((type == VersionType) && (length == VersionFrameLength)) {
            EcgVersionInfo version; /**< Decoded fixed-width version response. */
            version.bootloaderVersion = fixedText(packet, 7, 8);
            version.appVersion = fixedText(packet, 15, 8);
            version.buildDate = fixedText(packet, 23, 11);
            version.buildTime = fixedText(packet, 34, 8);
            m_versions.push_back(version);
        } else if (!((type == 0x00U || type == 0x01U ||
                      type == UpgradeType) &&
                     length == CommandLength)) {
            ++m_formatErrors;
        }
        m_buffer.remove(0, length);
    }
    return result;
}

QVector<EcgVersionInfo> EcgProtocol::takeVersions()
{
    QVector<EcgVersionInfo> versions = m_versions; /**< Records returned to the caller. */
    m_versions.clear();
    return versions;
}

QByteArray EcgProtocol::makeCommand(quint8 type, quint8 value, quint8 index)
{
    QByteArray packet; /**< Complete host-to-ECG command. */
    packet.reserve(CommandLength);
    packet.append(char(0xAAU));
    packet.append(char(0x55U));
    appendLe16(packet, CommandLength);
    packet.append(char(0x04U));
    packet.append(char(index));
    packet.append(char(type));
    packet.append(char(value));
    packet.append(char(0x00U));
    packet.append(char(0x00U));
    appendLe16(packet, crc16(packet));
    return packet;
}

QByteArray EcgProtocol::makeUpgradeCommand(quint8 index)
{
    QByteArray packet; /**< Complete upgrade-entry command. */
    packet.reserve(CommandLength);
    packet.append(char(0xAAU));
    packet.append(char(0x55U));
    appendLe16(packet, CommandLength);
    packet.append(char(0x04U));
    packet.append(char(index));
    packet.append(char(UpgradeType));
    packet.append(char(0x11U));
    packet.append(char(0x22U));
    packet.append(char(0x33U));
    appendLe16(packet, crc16(packet));
    return packet;
}
