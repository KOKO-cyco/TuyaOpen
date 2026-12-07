#include "tuya_cloud_types.h"

#if defined(ENABLE_TP) && (ENABLE_TP == 1)

#include <os/os.h>

#include "tal_api.h"

#include "tdl_tp_driver.h"
#include "driver/drv_tp.h"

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
static BOOL_T   sg_t9_tp_pressed = FALSE;
static uint16_t sg_t9_tp_x       = 0;
static uint16_t sg_t9_tp_y       = 0;

/***********************************************************
***********************function define**********************
***********************************************************/
static OPERATE_RET __t9_tp_open(TDD_TP_DEV_HANDLE_T device)
{
    (void)device;

    if (0 != drv_tp_open(BOARD_TP_X_MAX, BOARD_TP_Y_MAX, TP_MIRROR_NONE)) {
        return OPRT_COM_ERROR;
    }

    sg_t9_tp_pressed = FALSE;

    return OPRT_OK;
}

static OPERATE_RET __t9_tp_read(TDD_TP_DEV_HANDLE_T device, uint8_t max_num, TDL_TP_POS_T *point, uint8_t *point_num)
{
    tp_point_infor_t raw;
    BOOL_T           tapped = FALSE;

    (void)device;

    if (NULL == point || NULL == point_num || 0 == max_num) {
        return OPRT_INVALID_PARM;
    }

    *point_num = 0;

    while (0 == drv_tp_read(&raw)) {
        if (0 != raw.m_state) {
            sg_t9_tp_x       = raw.m_x;
            sg_t9_tp_y       = raw.m_y;
            sg_t9_tp_pressed = TRUE;
            tapped           = TRUE;
        } else {
            sg_t9_tp_pressed = FALSE;
        }
    }

    if (TRUE == sg_t9_tp_pressed || TRUE == tapped) {
        point->x   = sg_t9_tp_x;
        point->y   = sg_t9_tp_y;
        *point_num = 1;
    }

    return OPRT_OK;
}

static OPERATE_RET __t9_tp_close(TDD_TP_DEV_HANDLE_T device)
{
    (void)device;

    sg_t9_tp_pressed = FALSE;
    drv_tp_close();

    return OPRT_OK;
}

static TDD_TP_INTFS_T sg_t9_tp_intfs = {
    .open  = __t9_tp_open,
    .read  = __t9_tp_read,
    .close = __t9_tp_close,
};

OPERATE_RET t9_evb_tp_register(void)
{
    static uint8_t  sg_t9_tp_hdl;
    TDD_TP_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(cfg));

    cfg.x_max = BOARD_TP_X_MAX;
    cfg.y_max = BOARD_TP_Y_MAX;

    return tdl_tp_device_register(DISPLAY_NAME, (TDD_TP_DEV_HANDLE_T)&sg_t9_tp_hdl, &cfg, &sg_t9_tp_intfs);
}

#endif
