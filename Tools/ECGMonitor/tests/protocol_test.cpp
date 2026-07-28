/**
 * @file protocol_test.cpp
 * @brief ECG host command and response protocol regression tests.
 * @author Don
 * @date 2026-07-27
 * @version 1.2.0
 */

#include "../src/ecgprotocol.h"
#include <QCoreApplication>
#include <cassert>

static void appendLe16(QByteArray &data, quint16 value)
{
    data.append(char(value & 0xFF));
    data.append(char(value >> 8));
}

/**
 * @brief Decode a little-endian 16-bit test value.
 * @param data Address of two protocol bytes.
 * @return Decoded value.
 */
static quint16 readLe16(const char *data)
{
    return quint16(quint8(data[0])) | (quint16(quint8(data[1])) << 8);
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QByteArray packet("\xAA\x55", 2);
    appendLe16(packet, 16);
    packet.append(char(0x84)); packet.append(char(7));
    packet.append(char(0x02));
    appendLe16(packet, quint16(qint16(-123)));
    appendLe16(packet, 456);
    appendLe16(packet, quint16(qint16(-789)));
    packet.append(char(0x05));
    appendLe16(packet, EcgProtocol::crc16(packet));

    EcgProtocol parser;
    assert(parser.feed(QByteArray("noise") + packet.left(5)).isEmpty());
    const auto frames = parser.feed(packet.mid(5));
    assert(frames.size() == 1);
    assert(frames[0].index == 7 && frames[0].leadI == -123);
    assert(frames[0].leadII == 456 && frames[0].chestV == -789);
    assert(frames[0].leadStatus == 0x05);

    packet[9] ^= 1;
    assert(parser.feed(packet).isEmpty());
    assert(parser.crcErrors() == 1);

    const QByteArray start = EcgProtocol::makeCommand(0x01, 0x01, 9);
    assert(start.size() == 12);
    assert(quint8(start[4]) == 0x04 && quint8(start[5]) == 9);
    assert(quint8(start[6]) == 0x01 && quint8(start[7]) == 0x01);
    assert(EcgProtocol::crc16(start.left(10)) == readLe16(start.constData() + 10));

    const QByteArray upgrade = EcgProtocol::makeUpgradeCommand(11);
    assert(upgrade.size() == 12);
    assert(quint8(upgrade[5]) == 11 && quint8(upgrade[6]) == 0xFD);
    assert(quint8(upgrade[7]) == 0x11 && quint8(upgrade[8]) == 0x22);
    assert(quint8(upgrade[9]) == 0x33);
    assert(EcgProtocol::crc16(upgrade.left(10)) ==
           readLe16(upgrade.constData() + 10));

    QByteArray version("\xAA\x55", 2);
    appendLe16(version, 44);
    version.append(char(0x84)); version.append(char(10)); version.append(char(0xFF));
    version.append("00.00.01", 8);
    version.append("01.02.03", 8);
    version.append("Jul 27 2026", 11);
    version.append("16:30:00", 8);
    appendLe16(version, EcgProtocol::crc16(version));
    assert(parser.feed(version).isEmpty());
    const auto versions = parser.takeVersions();
    assert(versions.size() == 1);
    assert(versions[0].bootloaderVersion == "00.00.01");
    assert(versions[0].appVersion == "01.02.03");
    assert(versions[0].buildDate == "Jul 27 2026");
    assert(versions[0].buildTime == "16:30:00");
    return 0;
}
