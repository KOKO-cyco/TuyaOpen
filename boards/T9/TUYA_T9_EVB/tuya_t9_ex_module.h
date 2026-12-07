/**
 * @file tuya_t9_ex_module.h
 * @brief Board-level module configuration and registration API for the T9 EVB.
 *
 * Registers the optional T9 EVB modules: display, MIPI CSI camera and touch.
 *
 * @copyright Copyright (c) 2021-2026 Tuya Inc. All Rights Reserved.
 */

#ifndef __TUYA_T9_EX_MODULE_H__
#define __TUYA_T9_EX_MODULE_H__

#include "tuya_cloud_types.h"

#if defined(ENABLE_DISPLAY) && (ENABLE_DISPLAY == 1)
#include "tdd_disp_jd9165t.h"
#endif

#if defined(ENABLE_MIPI_CSI) && (ENABLE_MIPI_CSI == 1)
#include "tdd_camera_mipi_csi.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/***********************************************************
************************macro define************************
***********************************************************/
#if defined(ENABLE_DISPLAY) && (ENABLE_DISPLAY == 1)
/* TUYA_GPIO_NUM_MAX means "not wired" and the step is skipped. */
#define BOARD_LCD_RESET_PIN             TUYA_GPIO_NUM_7
#define BOARD_LCD_RESET_ACTIVE_LEVEL    TUYA_GPIO_LEVEL_LOW
#define BOARD_LCD_BL_PIN                TUYA_GPIO_NUM_5
#define BOARD_LCD_BL_ACTIVE_LEVEL       TUYA_GPIO_LEVEL_HIGH
#define BOARD_LCD_POWER_PIN             TUYA_GPIO_NUM_MAX
#endif

#if defined(ENABLE_MIPI_CSI) && (ENABLE_MIPI_CSI == 1)
#define BOARD_CAMERA_I2C_PORT           TUYA_I2C_NUM_1
#define BOARD_CAMERA_SCL_PIN            TUYA_GPIO_NUM_65
#define BOARD_CAMERA_SDA_PIN            TUYA_GPIO_NUM_64
#define BOARD_CAMERA_RESET_PIN          TUYA_GPIO_NUM_60
#define BOARD_CAMERA_RESET_ACTIVE_LEVEL TUYA_GPIO_LEVEL_HIGH
#define BOARD_CAMERA_POWER_PIN          TUYA_GPIO_NUM_MAX
#define BOARD_CAMERA_POWER_ACTIVE_LEVEL TUYA_GPIO_LEVEL_HIGH
#define BOARD_CAMERA_XCLK_PIN           TUYA_GPIO_NUM_59

#define BOARD_CAMERA_SENSOR_WIDTH       2304
#define BOARD_CAMERA_SENSOR_HEIGHT      1296
#define BOARD_CAMERA_SENSOR_FPS         20
#define BOARD_CAMERA_CH1_WIDTH          640
#define BOARD_CAMERA_CH1_HEIGHT         480
#endif

#if defined(ENABLE_TP) && (ENABLE_TP == 1)
#define BOARD_TP_X_MAX                  1024
#define BOARD_TP_Y_MAX                  600
#endif

/***********************************************************
********************function declaration********************
***********************************************************/
/**
 * @brief Registers the optional board modules (display, camera, touch).
 *
 * @return Returns OPRT_OK on success, or an appropriate error code on failure.
 */
OPERATE_RET board_register_ex_module(void);

#if defined(ENABLE_TP) && (ENABLE_TP == 1)
OPERATE_RET t9_evb_tp_register(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* __TUYA_T9_EX_MODULE_H__ */
