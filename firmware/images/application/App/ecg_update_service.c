/**
 * @file ecg_update_service.c
 * @brief Implement the legacy 0x55AA UART update commands on YiCore MCUboot.
 * @author Don
 * @date 2026-07-28
 * @version 1.0.0
 */

#include "ecg_update_service.h"

#include <string.h>

#include "stm32f1xx_hal.h"
#include "yi_build_info.h"
#include "yi_generated.h"
#include "yi_mcuboot_layout_stm32f103xe.h"
#include "yi_mcuboot_update.h"
#include "yi_uart.h"

#define ECG_UPDATE_HARDWARE_ID 1U
#define ECG_UPDATE_PROTOCOL_SOF1 0xAAU
#define ECG_UPDATE_PROTOCOL_SOF2 0x55U
#define ECG_UPDATE_PROTOCOL_VERSION 0x01U
#define ECG_UPDATE_RESPONSE_BIT 0x80U
#define ECG_UPDATE_MAX_PAYLOAD 260U
#define ECG_UPDATE_BODY_HEADER_SIZE 6U
#define ECG_UPDATE_CRC_SIZE 2U
#define ECG_UPDATE_BODY_SIZE \
    (ECG_UPDATE_BODY_HEADER_SIZE + ECG_UPDATE_MAX_PAYLOAD + ECG_UPDATE_CRC_SIZE)
#define ECG_UPDATE_CONFIRM_DELAY_MS 5000U

#define ECG_UPDATE_CMD_QUERY_INFO 0x01U
#define ECG_UPDATE_CMD_BEGIN 0x10U
#define ECG_UPDATE_CMD_WRITE 0x11U
#define ECG_UPDATE_CMD_FINISH 0x12U
#define ECG_UPDATE_CMD_QUERY_STATUS 0x13U
#define ECG_UPDATE_CMD_REBOOT 0x14U
#define ECG_UPDATE_STATUS_FRAME_ERROR 0xE0U
#define ECG_UPDATE_STATUS_CRC_ERROR 0xE1U
#define ECG_UPDATE_STATUS_UNSUPPORTED 0xE2U

typedef enum
{
    ECG_UPDATE_WAIT_SOF1 = 0, /**< Waiting for first start byte. */
    ECG_UPDATE_WAIT_SOF2, /**< First start byte received. */
    ECG_UPDATE_READ_BODY /**< Receiving version through trailing CRC. */
} ecg_update_parser_state_t;

static yi_device_t *ecg_update_uart; /**< Shared USART1 response device. */
static yi_mcuboot_update_t ecg_update; /**< Complete package/update context. */
static uint8_t ecg_update_body[ECG_UPDATE_BODY_SIZE]; /**< In-progress protocol body. */
static uint16_t ecg_update_body_index; /**< Received body byte count. */
static uint16_t ecg_update_body_expected; /**< Expected complete body byte count. */
static ecg_update_parser_state_t ecg_update_parser; /**< Streaming parser state. */
static bool ecg_update_finish_ok; /**< Allows reboot only after a successful FINISH. */
static bool ecg_update_confirmed; /**< Prevents repeated primary confirmation writes. */
static uint32_t ecg_update_health_start; /**< HAL tick at successful service initialization. */

/**
 * @brief Decode a little-endian 16-bit integer.
 * @param data Two input bytes.
 * @return Decoded value.
 */
static uint16_t ecg_update_get_u16(const uint8_t *data)
{
    return (uint16_t)data[0] | ((uint16_t)data[1] << 8U);
}

/**
 * @brief Decode a little-endian 32-bit integer.
 * @param data Four input bytes.
 * @return Decoded value.
 */
static uint32_t ecg_update_get_u32(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8U) |
           ((uint32_t)data[2] << 16U) | ((uint32_t)data[3] << 24U);
}

/**
 * @brief Encode a little-endian 16-bit integer.
 * @param data Two output bytes.
 * @param value Value to encode.
 */
static void ecg_update_put_u16(uint8_t *data, uint16_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
}

/**
 * @brief Encode a little-endian 32-bit integer.
 * @param data Four output bytes.
 * @param value Value to encode.
 */
static void ecg_update_put_u32(uint8_t *data, uint32_t value)
{
    data[0] = (uint8_t)value;
    data[1] = (uint8_t)(value >> 8U);
    data[2] = (uint8_t)(value >> 16U);
    data[3] = (uint8_t)(value >> 24U);
}

/**
 * @brief Calculate CRC-16/MODBUS over one protocol body.
 * @param data Input bytes.
 * @param length Input length.
 * @return CRC value.
 */
static uint16_t ecg_update_crc16(const uint8_t *data, uint32_t length)
{
    uint16_t crc = 0xFFFFU; /**< Running CRC accumulator. */
    uint8_t bit; /**< Current input bit. */
    while(length-- != 0U)
    {
        crc ^= *data++;
        for(bit = 0U; bit < 8U; bit++)
        {
            crc = ((crc & 1U) != 0U) ?
                  (uint16_t)((crc >> 1U) ^ 0xA001U) :
                  (uint16_t)(crc >> 1U);
        }
    }
    return crc;
}

/**
 * @brief Parse the numeric components of generated application version text.
 * @param version Output semantic version.
 */
static void ecg_update_current_version(yi_mcuboot_version_t *version)
{
    const char *text = yi_build_info_get()->version; /**< Generated dotted version text. */
    uint16_t *fields[4] = /**< Major, minor, patch, and optional build outputs. */
    {
        &version->major, &version->minor, &version->patch, &version->build
    };
    uint8_t field = 0U; /**< Current semantic version field. */

    memset(version, 0, sizeof(*version));
    while((*text != '\0') && (field < 4U))
    {
        if((*text >= '0') && (*text <= '9'))
        {
            *fields[field] = (uint16_t)((*fields[field] * 10U) +
                                       (uint16_t)(*text - '0'));
        }
        else if(*text == '.')
        {
            field++;
        }
        else
        {
            break;
        }
        text++;
    }
}

/**
 * @brief Reset protocol framing without changing update state.
 */
static void ecg_update_parser_reset(void)
{
    ecg_update_parser = ECG_UPDATE_WAIT_SOF1;
    ecg_update_body_index = 0U;
    ecg_update_body_expected = 0U;
}

/**
 * @brief Send one legacy protocol response.
 * @param command Request command.
 * @param sequence Request sequence.
 * @param status Status byte.
 * @param data Optional response data.
 * @param data_length Response data byte count, at most 19.
 */
static void ecg_update_send(uint8_t command, uint8_t sequence,
                            uint8_t status, const uint8_t *data,
                            uint16_t data_length)
{
    uint8_t frame[32]; /**< Complete bounded response frame. */
    uint16_t payload_length = (uint16_t)(2U + data_length); /**< Status plus response data. */
    uint16_t frame_length = (uint16_t)(10U + payload_length); /**< Bytes including start and CRC. */
    uint16_t crc; /**< Body CRC appended little-endian. */

    if((data_length > 19U) || ((data == NULL) && (data_length != 0U)))
    {
        return;
    }
    frame[0] = ECG_UPDATE_PROTOCOL_SOF1;
    frame[1] = ECG_UPDATE_PROTOCOL_SOF2;
    frame[2] = ECG_UPDATE_PROTOCOL_VERSION;
    frame[3] = command | ECG_UPDATE_RESPONSE_BIT;
    frame[4] = sequence;
    frame[5] = 0U;
    ecg_update_put_u16(&frame[6], payload_length);
    frame[8] = status;
    frame[9] = 0U;
    if(data_length != 0U)
    {
        memcpy(&frame[10], data, data_length);
    }
    crc = ecg_update_crc16(&frame[2], 6U + payload_length);
    ecg_update_put_u16(&frame[8U + payload_length], crc);
    (void)yi_uart_write(ecg_update_uart, frame, frame_length);
}

/**
 * @brief Dispatch one CRC-valid legacy update frame.
 */
static void ecg_update_dispatch(void)
{
    uint8_t command = ecg_update_body[1]; /**< Requested command. */
    uint8_t sequence = ecg_update_body[2]; /**< Host sequence echoed in response. */
    uint16_t length = ecg_update_get_u16(&ecg_update_body[4]); /**< Payload byte count. */
    const uint8_t *payload = &ecg_update_body[6]; /**< Command payload. */
    yi_mcuboot_update_status_t status = YI_MCUBOOT_UPDATE_OK; /**< Command result. */
    uint8_t response[17] = {0U}; /**< Largest command response data. */

    switch(command)
    {
        case ECG_UPDATE_CMD_QUERY_INFO:
            if(length != 0U)
            {
                ecg_update_send(command, sequence,
                                ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                return;
            }
            ecg_update_put_u16(&response[0], ECG_UPDATE_HARDWARE_ID);
            ecg_update_put_u16(&response[2], 256U);
            ecg_update_put_u16(&response[4], ecg_update.config.current_version.major);
            ecg_update_put_u16(&response[6], ecg_update.config.current_version.minor);
            ecg_update_put_u16(&response[8], ecg_update.config.current_version.patch);
            ecg_update_put_u16(&response[10], ecg_update.config.current_version.build);
            ecg_update_put_u32(&response[12],
                ecg_update.config.secondary.size - ecg_update.config.trailer_size);
            response[16] = yi_mcuboot_update_active(&ecg_update) ? 1U : 0U;
            ecg_update_send(command, sequence, YI_MCUBOOT_UPDATE_OK,
                            response, sizeof(response));
            return;

        case ECG_UPDATE_CMD_BEGIN:
            if(length != sizeof(yi_mcuboot_package_header_t))
            {
                ecg_update_send(command, sequence,
                                ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                return;
            }
            status = yi_mcuboot_update_begin(&ecg_update,
                (const yi_mcuboot_package_header_t *)payload);
            ecg_update_finish_ok = false;
            ecg_update_put_u32(response,
                               yi_mcuboot_update_received(&ecg_update));
            ecg_update_send(command, sequence, (uint8_t)status,
                            response, (status == YI_MCUBOOT_UPDATE_OK) ? 4U : 0U);
            return;

        case ECG_UPDATE_CMD_WRITE:
            if((length < 6U) || (length > 260U) ||
               (((length - 4U) & 1U) != 0U))
            {
                ecg_update_send(command, sequence,
                                ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                return;
            }
            status = yi_mcuboot_update_write(&ecg_update,
                ecg_update_get_u32(payload), &payload[4], length - 4U);
            ecg_update_put_u32(response,
                               yi_mcuboot_update_received(&ecg_update));
            ecg_update_send(command, sequence, (uint8_t)status, response, 4U);
            return;

        case ECG_UPDATE_CMD_FINISH:
            if(length != 0U)
            {
                ecg_update_send(command, sequence,
                                ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                return;
            }
            status = yi_mcuboot_update_finish(&ecg_update);
            ecg_update_finish_ok = status == YI_MCUBOOT_UPDATE_OK;
            ecg_update_send(command, sequence, (uint8_t)status, NULL, 0U);
            return;

        case ECG_UPDATE_CMD_QUERY_STATUS:
            if(length != 0U)
            {
                ecg_update_send(command, sequence,
                                ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                return;
            }
            response[0] = yi_mcuboot_update_active(&ecg_update) ? 1U : 0U;
            ecg_update_put_u32(&response[4],
                               yi_mcuboot_update_received(&ecg_update));
            ecg_update_send(command, sequence, YI_MCUBOOT_UPDATE_OK,
                            response, 8U);
            return;

        case ECG_UPDATE_CMD_REBOOT:
            if((length != 0U) || !ecg_update_finish_ok)
            {
                ecg_update_send(command, sequence,
                    (length != 0U) ? ECG_UPDATE_STATUS_FRAME_ERROR :
                    YI_MCUBOOT_UPDATE_STATE_ERROR, NULL, 0U);
                return;
            }
            ecg_update_send(command, sequence, YI_MCUBOOT_UPDATE_OK, NULL, 0U);
            HAL_Delay(50U);
            NVIC_SystemReset();
            return;

        default:
            ecg_update_send(command, sequence,
                            ECG_UPDATE_STATUS_UNSUPPORTED, NULL, 0U);
            return;
    }
}

int ecg_update_service_init(yi_device_t *uart)
{
    yi_device_t *flash = YI_DT_GET(FLASH0); /**< Internal STM32 flash device. */
    yi_mcuboot_update_config_t config; /**< Product partitions and update policy. */

    if(!yi_device_is_ready(uart) || !yi_device_is_ready(flash))
    {
        return -1;
    }
    memset(&config, 0, sizeof(config));
    config.primary.name = "image-0";
    config.primary.flash = flash;
    config.primary.offset = YI_MCUBOOT_PRIMARY_OFFSET;
    config.primary.size = YI_MCUBOOT_SLOT_SIZE;
    config.secondary.name = "image-1";
    config.secondary.flash = flash;
    config.secondary.offset = YI_MCUBOOT_SECONDARY_OFFSET;
    config.secondary.size = YI_MCUBOOT_SLOT_SIZE;
    config.state.name = "update-state";
    config.state.flash = flash;
    config.state.offset = YI_MCUBOOT_UPDATE_STATE_OFFSET;
    config.state.size = YI_MCUBOOT_UPDATE_STATE_SIZE;
    config.hardware_id = ECG_UPDATE_HARDWARE_ID;
    config.image_header_size = YI_MCUBOOT_IMAGE_HEADER_SIZE;
    config.trailer_size = YI_MCUBOOT_ERASE_SIZE;
    ecg_update_current_version(&config.current_version);

    ecg_update_uart = uart;
    ecg_update_finish_ok = false;
    ecg_update_confirmed = false;
    ecg_update_health_start = HAL_GetTick();
    ecg_update_parser_reset();
    return (yi_mcuboot_update_init(&ecg_update, &config) ==
            YI_MCUBOOT_UPDATE_OK) ? 0 : -1;
}

void ecg_update_service_feed(uint8_t byte)
{
    switch(ecg_update_parser)
    {
        case ECG_UPDATE_WAIT_SOF1:
            if(byte == ECG_UPDATE_PROTOCOL_SOF1)
            {
                ecg_update_parser = ECG_UPDATE_WAIT_SOF2;
            }
            break;
        case ECG_UPDATE_WAIT_SOF2:
            if(byte == ECG_UPDATE_PROTOCOL_SOF2)
            {
                ecg_update_parser = ECG_UPDATE_READ_BODY;
                ecg_update_body_index = 0U;
            }
            else if(byte != ECG_UPDATE_PROTOCOL_SOF1)
            {
                ecg_update_parser = ECG_UPDATE_WAIT_SOF1;
            }
            break;
        case ECG_UPDATE_READ_BODY:
            ecg_update_body[ecg_update_body_index++] = byte;
            if(ecg_update_body_index == ECG_UPDATE_BODY_HEADER_SIZE)
            {
                uint16_t length = ecg_update_get_u16(&ecg_update_body[4]); /**< Declared payload length. */
                if((ecg_update_body[0] != ECG_UPDATE_PROTOCOL_VERSION) ||
                   (ecg_update_body[3] != 0U) ||
                   (length > ECG_UPDATE_MAX_PAYLOAD))
                {
                    ecg_update_send(ecg_update_body[1], ecg_update_body[2],
                                    ECG_UPDATE_STATUS_FRAME_ERROR, NULL, 0U);
                    ecg_update_parser_reset();
                    break;
                }
                ecg_update_body_expected = (uint16_t)(
                    ECG_UPDATE_BODY_HEADER_SIZE + length + ECG_UPDATE_CRC_SIZE);
            }
            if((ecg_update_body_expected != 0U) &&
               (ecg_update_body_index == ecg_update_body_expected))
            {
                uint16_t received = ecg_update_get_u16(
                    &ecg_update_body[ecg_update_body_expected - 2U]); /**< Frame CRC. */
                uint16_t calculated = ecg_update_crc16(
                    ecg_update_body, ecg_update_body_expected - 2U); /**< Calculated CRC. */
                if(received == calculated)
                {
                    ecg_update_dispatch();
                }
                else
                {
                    ecg_update_send(ecg_update_body[1], ecg_update_body[2],
                                    ECG_UPDATE_STATUS_CRC_ERROR, NULL, 0U);
                }
                ecg_update_parser_reset();
            }
            break;
        default:
            ecg_update_parser_reset();
            break;
    }
}

void ecg_update_service_process(bool healthy)
{
    if(healthy && !ecg_update_confirmed &&
       ((HAL_GetTick() - ecg_update_health_start) >=
        ECG_UPDATE_CONFIRM_DELAY_MS))
    {
        ecg_update_confirmed =
            yi_mcuboot_update_confirm(&ecg_update) == YI_MCUBOOT_UPDATE_OK;
    }
}

bool ecg_update_service_active(void)
{
    return yi_mcuboot_update_active(&ecg_update);
}
