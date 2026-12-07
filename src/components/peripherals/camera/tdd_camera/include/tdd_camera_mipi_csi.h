/**
 * @file tdd_camera_mipi_csi.h
 * @brief MIPI CSI camera TDD driver interface header
 *
 * This header file defines the MIPI CSI camera driver interface for the T9
 * platform. It wraps the tkl_mipi_csi TKL interface into the TDL camera
 * framework: ch1 (ISP secondary path) feeds the raw frame callback and
 * ch3 (ISP main path H264 encoder) feeds the encoded frame callback, while
 * ch2 (display pipeline) is exposed as an optional direct callback.
 *
 * @copyright Copyright (c) 2021-2026 Tuya Inc. All Rights Reserved.
 */

#ifndef __TDD_CAMERA_MIPI_CSI_H__
#define __TDD_CAMERA_MIPI_CSI_H__

#include "tuya_cloud_types.h"
#include "tdl_camera_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    TUYA_I2C_NUM_E   port;
    TUYA_GPIO_NUM_E  scl;
    TUYA_GPIO_NUM_E  sda;
    TUYA_GPIO_CTRL_T reset;
    TUYA_GPIO_CTRL_T power_ctrl;
    TUYA_GPIO_NUM_E  clk;
} TDD_MIPI_CSI_BOARD_CFG_T;

typedef struct {
    uint16_t         width;
    uint16_t         height;
    uint8_t          fps;
    TUYA_FRAME_FMT_E format;
} TDD_MIPI_CSI_SENSOR_CFG_T;

typedef struct {
    uint16_t         width;
    uint16_t         height;
    TUYA_FRAME_FMT_E format;
} TDD_MIPI_CSI_CH1_CFG_T;

typedef struct {
    uint16_t                    width;
    uint16_t                    height;
    TUYA_ENCODE_BITRATE_LEVEL_E level;
} TDD_MIPI_CSI_CH3_CFG_T;

typedef struct {
    uint16_t            width;
    uint16_t            height;
    TUYA_FRAME_FMT_E    format;
    TUYA_FRAME_ROTATE_E rotate;
    TUYA_MEDIA_BUF_CB   cb;
    VOID_T             *arg;
} TDD_MIPI_CSI_CH2_CFG_T;

typedef struct {
    TDD_MIPI_CSI_BOARD_CFG_T  board;
    TDD_MIPI_CSI_SENSOR_CFG_T sensor;
    BOOL_T                    ch1_enable;
    TDD_MIPI_CSI_CH1_CFG_T    ch1;
    BOOL_T                    ch3_enable;
    TDD_MIPI_CSI_CH3_CFG_T    ch3;
    BOOL_T                    ch2_enable;
    TDD_MIPI_CSI_CH2_CFG_T    ch2;
} TDD_CAMERA_MIPI_CSI_CFG_T;

/***********************************************************
********************function declaration********************
***********************************************************/

/**
 * @brief Register a MIPI CSI camera device
 * @param name Camera device name
 * @param cfg Pointer to camera configuration structure containing board
 *            wiring, sensor geometry and per-channel output policy. The
 *            content is copied, the caller may release it after the call.
 * @return OPRT_OK on success, error code otherwise
 */
OPERATE_RET tdd_camera_mipi_csi_register(char *name, TDD_CAMERA_MIPI_CSI_CFG_T *cfg);

/**
 * @brief Get the last lifecycle/error event reported by the TKL layer
 * @param event Pointer to store the event value
 * @return OPRT_OK on success, error code otherwise
 */
OPERATE_RET tdd_camera_mipi_csi_get_last_event(TUYA_CAMERA_EVENT_E *event);

OPERATE_RET tdd_camera_mipi_csi_set_mirror_flip(BOOL_T hmirror, BOOL_T vflip);
OPERATE_RET tdd_camera_mipi_csi_get_mirror_flip(BOOL_T *hmirror, BOOL_T *vflip);
OPERATE_RET tdd_camera_mipi_csi_set_pp(TUYA_CAMERA_FRAME_CHANNEL_E channel, uint16_t width, uint16_t height);
OPERATE_RET tdd_camera_mipi_csi_set_gop(uint32_t gop);
OPERATE_RET tdd_camera_mipi_csi_force_idr(VOID_T);
OPERATE_RET tdd_camera_mipi_csi_set_osd(TUYA_CAMERA_FRAME_CHANNEL_E channel, CONST TUYA_OSD_T *osd);
OPERATE_RET tdd_camera_mipi_csi_get_exposure_luminance(uint32_t *luminance);
OPERATE_RET tdd_camera_mipi_csi_set_color_to_gray(BOOL_T enable);
OPERATE_RET tdd_camera_mipi_csi_cancel_channel(TUYA_CAMERA_FRAME_CHANNEL_E channel);
OPERATE_RET tdd_camera_mipi_csi_resume_channel(TUYA_CAMERA_FRAME_CHANNEL_E channel);

#ifdef __cplusplus
}
#endif

#endif /* __TDD_CAMERA_MIPI_CSI_H__ */
