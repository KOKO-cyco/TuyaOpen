/**
 * @file tuya_t9_ex_module.c
 * @brief Board-level module registration for the T9 EVB.
 *
 * Registers the optional T9 EVB modules: display, MIPI CSI camera and touch.
 *
 * @copyright Copyright (c) 2021-2026 Tuya Inc. All Rights Reserved.
 */

#include "tal_api.h"

#include "tuya_t9_ex_module.h"

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/

/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/

/***********************************************************
***********************function define**********************
***********************************************************/
#if defined(ENABLE_DISPLAY) && (ENABLE_DISPLAY == 1)
static OPERATE_RET __board_register_display(void)
{
    TDD_DISP_MIPI_BOARD_IO_T io;

    memset(&io, 0, sizeof(io));

    io.reset.pin          = BOARD_LCD_RESET_PIN;
    io.reset.active_level = BOARD_LCD_RESET_ACTIVE_LEVEL;
    io.power.pin          = BOARD_LCD_POWER_PIN;
    io.power.active_level = TUYA_GPIO_LEVEL_HIGH;

    io.bl.type              = TUYA_DISP_BL_TP_GPIO;
    io.bl.gpio.pin          = BOARD_LCD_BL_PIN;
    io.bl.gpio.active_level = BOARD_LCD_BL_ACTIVE_LEVEL;

    io.rotation         = TUYA_DISPLAY_ROTATION_270;
    io.is_swap          = false;
    io.input_decompress = false;
    io.gpio_drive_cap   = TUYA_GPIO_DRIVE_CAP_3;
    io.max_inflight     = 4;

    return tdd_disp_mipi_jd9165t_register(DISPLAY_NAME, &io);
}
#endif

#if defined(ENABLE_MIPI_CSI) && (ENABLE_MIPI_CSI == 1)
static OPERATE_RET __board_register_camera(void)
{
    TDD_CAMERA_MIPI_CSI_CFG_T cfg;

    memset(&cfg, 0, sizeof(cfg));

    cfg.board.port                      = BOARD_CAMERA_I2C_PORT;
    cfg.board.scl                       = BOARD_CAMERA_SCL_PIN;
    cfg.board.sda                       = BOARD_CAMERA_SDA_PIN;
    cfg.board.reset.pin                 = BOARD_CAMERA_RESET_PIN;
    cfg.board.reset.active_level        = BOARD_CAMERA_RESET_ACTIVE_LEVEL;
    cfg.board.power_ctrl.pin            = BOARD_CAMERA_POWER_PIN;
    cfg.board.power_ctrl.active_level   = BOARD_CAMERA_POWER_ACTIVE_LEVEL;
    cfg.board.clk                       = BOARD_CAMERA_XCLK_PIN;

    cfg.sensor.width                    = BOARD_CAMERA_SENSOR_WIDTH;
    cfg.sensor.height                   = BOARD_CAMERA_SENSOR_HEIGHT;
    cfg.sensor.fps                      = BOARD_CAMERA_SENSOR_FPS;
    cfg.sensor.format                   = TUYA_FRAME_FMT_BGGR10;

    cfg.ch1_enable                      = TRUE;
    cfg.ch1.width                       = BOARD_CAMERA_CH1_WIDTH;
    cfg.ch1.height                      = BOARD_CAMERA_CH1_HEIGHT;
    cfg.ch1.format                      = TUYA_FRAME_FMT_NV12;

    return tdd_camera_mipi_csi_register(CAMERA_NAME, &cfg);
}
#endif

OPERATE_RET board_register_ex_module(void)
{
    OPERATE_RET rt = OPRT_OK;

#if defined(ENABLE_DISPLAY) && (ENABLE_DISPLAY == 1)
    TUYA_CALL_ERR_RETURN(__board_register_display());
#endif

#if defined(ENABLE_MIPI_CSI) && (ENABLE_MIPI_CSI == 1)
    TUYA_CALL_ERR_RETURN(__board_register_camera());
#endif

#if defined(ENABLE_TP) && (ENABLE_TP == 1)
    TUYA_CALL_ERR_RETURN(t9_evb_tp_register());
#endif

    return rt;
}
