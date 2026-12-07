/**
 * @file tdd_camera_mipi_csi.c
 * @brief MIPI CSI camera TDD driver for the T9 platform
 *
 * Wraps tkl_mipi_csi into the TDL camera framework:
 *  - ch1 (ISP secondary path)  -> raw frame callback    (push, memcpy)
 *  - ch3 (ISP main path H264E) -> encoded frame callback(push, memcpy)
 *  - ch2 (display pipeline)    -> registered callback   (direct, no copy)
 *
 * @copyright Copyright (c) 2021-2026 Tuya Inc. All Rights Reserved.
 */

#include <string.h>

#include "tuya_cloud_types.h"
#include "tal_api.h"

#include "tdl_camera_driver.h"
#include "tkl_mipi_csi.h"
#include "tdd_camera_mipi_csi.h"

/***********************************************************
************************macro define************************
***********************************************************/

/***********************************************************
***********************typedef define***********************
***********************************************************/
typedef struct {
    char                      name[CAMERA_DEV_NAME_MAX_LEN + 1];
    TDD_CAMERA_MIPI_CSI_CFG_T cfg;
    volatile BOOL_T           is_started;
    UINT32_T                  frame_id;
    TUYA_CAMERA_EVENT_E       last_event;
} MIPI_CSI_DEV_T;

/***********************************************************
********************function declaration********************
***********************************************************/

/***********************************************************
***********************variable define**********************
***********************************************************/
static MIPI_CSI_DEV_T *sg_mipi_csi = NULL;

/***********************************************************
***********************function define**********************
***********************************************************/
static TDD_CAMERA_DEV_HANDLE_T __mipi_csi_hdl(VOID_T)
{
    return (TDD_CAMERA_DEV_HANDLE_T)sg_mipi_csi;
}

static VOID_T __mipi_csi_event_cb(TUYA_CAMERA_EVENT_E event, VOID_T *arg)
{
    MIPI_CSI_DEV_T *dev = (MIPI_CSI_DEV_T *)arg;

    if (NULL != dev) {
        dev->last_event = event;
    }
}

static VOID_T __mipi_csi_buf_free(CONST TUYA_MEDIA_BUF_T *buf)
{
    if (NULL != buf && NULL != buf->free_cb) {
        buf->free_cb((TUYA_MEDIA_BUF_T *)buf);
    }
}

static VOID_T __mipi_csi_buf_free_one(VOID_T *owner)
{
    __mipi_csi_buf_free((CONST TUYA_MEDIA_BUF_T *)owner);
}

static TUYA_FRAME_FMT_E __out_fmt_to_frame_fmt(UINT32_T raw_fmt)
{
    switch (raw_fmt) {
    case TDL_CAMERA_FMT_NV12:
        return TUYA_FRAME_FMT_NV12;
    case TDL_CAMERA_FMT_YUV422:
        return TUYA_FRAME_FMT_YUV422;
    default:
        return (TUYA_FRAME_FMT_E)0xFFU;
    }
}

static VOID_T __mipi_csi_raw_push(CONST TUYA_MEDIA_BUF_T *buf)
{
    MIPI_CSI_DEV_T     *dev   = (MIPI_CSI_DEV_T *)buf->user_args;
    TDD_CAMERA_FRAME_T *frame = NULL;

    if (NULL == dev) {
        return;
    }

    frame = tdl_camera_create_tdd_frame(__mipi_csi_hdl(), buf->format);
    if (NULL == frame) {
        __mipi_csi_buf_free(buf);
        return;
    }

    frame->frame.data        = buf->buffer;
    frame->frame.data_len    = buf->length;
    frame->frame.width       = buf->width;
    frame->frame.height      = buf->height;
    frame->frame.is_complete = 1;
    frame->frame.id          = dev->frame_id++;

    tdl_camera_post_tdd_frame_owner(__mipi_csi_hdl(), frame, (VOID_T *)buf, __mipi_csi_buf_free_one);
}

static VOID_T __mipi_csi_raw_cb(CONST TUYA_MEDIA_BUF_T *buf)
{
    __mipi_csi_raw_push(buf);
}

static VOID_T __mipi_csi_enc_push(CONST TUYA_MEDIA_BUF_T *buf)
{
    MIPI_CSI_DEV_T     *dev   = (MIPI_CSI_DEV_T *)buf->user_args;
    TDD_CAMERA_FRAME_T *frame = NULL;

    if (NULL == dev) {
        return;
    }

    frame = tdl_camera_create_tdd_frame(__mipi_csi_hdl(), TUYA_FRAME_FMT_H264);
    if (NULL == frame) {
        return;
    }

    if (buf->length > frame->frame.data_len) {
        tdl_camera_release_tdd_frame(__mipi_csi_hdl(), frame);
        return;
    }

    memcpy(frame->frame.data, buf->buffer, buf->length);
    frame->frame.data_len    = buf->length;
    frame->frame.width       = buf->width;
    frame->frame.height      = buf->height;
    frame->frame.is_complete = 1;
    frame->frame.is_i_frame  = (buf->format == TUYA_FRAME_FMT_H264_I) ? 1 : 0;
    frame->frame.id          = dev->frame_id++;

    tdl_camera_post_tdd_frame(__mipi_csi_hdl(), frame);
}

static VOID_T __mipi_csi_enc_cb(CONST TUYA_MEDIA_BUF_T *buf)
{
    __mipi_csi_enc_push(buf);
    __mipi_csi_buf_free(buf);
}

static OPERATE_RET __mipi_csi_open(TDD_CAMERA_DEV_HANDLE_T device, TDD_CAMERA_OPEN_CFG_T *cfg)
{
    OPERATE_RET              rt  = OPRT_OK;
    MIPI_CSI_DEV_T          *dev = (MIPI_CSI_DEV_T *)device;
    TUYA_MIPI_CSI_BASE_CFG_T tkl_cfg;
    TUYA_MEDIA_OUTPUT_CFG_T  outputs[3];
    UINT8_T                  cnt      = 0;
    UINT16_T                 out_w    = 0;
    UINT16_T                 out_h    = 0;
    BOOL_T                   want_raw = FALSE;
    BOOL_T                   want_enc = FALSE;
    TDL_CAMERA_FMT_E         out_fmt;

    if (NULL == dev || NULL == cfg) {
        return OPRT_INVALID_PARM;
    }

    out_fmt = cfg->out_fmt & (TDL_CAMERA_FMT_E)~TDL_CAMERA_FMT_JPEG;

    if (TRUE == dev->is_started) {
        return OPRT_OK;
    }

    if (cfg->out_fmt & TDL_CAMERA_FMT_JPEG) {
        PR_WARN("mipi csi: jpeg output not supported, only h264 on ch3");
    }

    want_raw = (out_fmt & TDL_IMG_FMT_RAW_MASK) ? TRUE : FALSE;
    want_enc = (out_fmt & TDL_IMG_FMT_ENCODED_MASK) ? TRUE : FALSE;

    if (!want_raw && !want_enc) {
        return OPRT_INVALID_PARM;
    }
    if (want_raw && !dev->cfg.ch1_enable) {
        return OPRT_NOT_SUPPORTED;
    }
    if (want_enc && !dev->cfg.ch3_enable) {
        return OPRT_NOT_SUPPORTED;
    }
    if (want_raw) {
        TUYA_FRAME_FMT_E req = __out_fmt_to_frame_fmt(cfg->out_fmt & TDL_IMG_FMT_RAW_MASK);
        if (TUYA_FRAME_FMT_UNKNOWN == req || req != dev->cfg.ch1.format) {
            PR_ERR("mipi csi: raw output fmt %d not supported (ch1 delivers %d)",
                   (int)(cfg->out_fmt & TDL_IMG_FMT_RAW_MASK), (int)dev->cfg.ch1.format);
            return OPRT_NOT_SUPPORTED;
        }
    }

    out_w = (0 != cfg->width) ? cfg->width : dev->cfg.ch1.width;
    out_h = (0 != cfg->height) ? cfg->height : dev->cfg.ch1.height;

    memset(outputs, 0, sizeof(outputs));

    if (want_raw) {
        outputs[cnt].channel = TUYA_CAMERA_FRAME_CHANNEL_1;
        outputs[cnt].width   = out_w;
        outputs[cnt].height  = out_h;
        outputs[cnt].format  = dev->cfg.ch1.format;
        outputs[cnt].rotate  = TUYA_FRAME_ROTATE_0;
        outputs[cnt].cb      = __mipi_csi_raw_cb;
        outputs[cnt].arg     = dev;
        cnt++;
    }

    if (dev->cfg.ch2_enable && NULL != dev->cfg.ch2.cb) {
        outputs[cnt].channel = TUYA_CAMERA_FRAME_CHANNEL_2;
        outputs[cnt].width   = dev->cfg.ch2.width;
        outputs[cnt].height  = dev->cfg.ch2.height;
        outputs[cnt].format  = dev->cfg.ch2.format;
        outputs[cnt].rotate  = dev->cfg.ch2.rotate;
        outputs[cnt].cb      = dev->cfg.ch2.cb;
        outputs[cnt].arg     = dev->cfg.ch2.arg;
        cnt++;
    }

    if (want_enc) {
        out_w                = (0 != cfg->width) ? cfg->width : dev->cfg.ch3.width;
        out_h                = (0 != cfg->height) ? cfg->height : dev->cfg.ch3.height;
        outputs[cnt].channel = TUYA_CAMERA_FRAME_CHANNEL_3;
        outputs[cnt].width   = out_w;
        outputs[cnt].height  = out_h;
        outputs[cnt].format  = TUYA_FRAME_FMT_H264;
        outputs[cnt].gop     = 0;
        outputs[cnt].level   = dev->cfg.ch3.level ? dev->cfg.ch3.level : TUYA_ENCODE_BITRATE_LEVEL_MEDIUM;
        outputs[cnt].cb      = __mipi_csi_enc_cb;
        outputs[cnt].arg     = dev;
        cnt++;
    }

    memset(&tkl_cfg, 0, sizeof(tkl_cfg));
    tkl_cfg.board_cfg.port       = dev->cfg.board.port;
    tkl_cfg.board_cfg.scl        = dev->cfg.board.scl;
    tkl_cfg.board_cfg.sda        = dev->cfg.board.sda;
    tkl_cfg.board_cfg.reset      = dev->cfg.board.reset;
    tkl_cfg.board_cfg.power_ctrl = dev->cfg.board.power_ctrl;
    tkl_cfg.board_cfg.clk        = dev->cfg.board.clk;
    tkl_cfg.sensor_cfg.width     = dev->cfg.sensor.width;
    tkl_cfg.sensor_cfg.height    = dev->cfg.sensor.height;
    tkl_cfg.sensor_cfg.fps       = (0 != cfg->fps) ? cfg->fps : dev->cfg.sensor.fps;
    tkl_cfg.sensor_cfg.format    = dev->cfg.sensor.format;
    tkl_cfg.output_num           = cnt;
    tkl_cfg.outputs              = outputs;
    tkl_cfg.event_cb             = __mipi_csi_event_cb;
    tkl_cfg.event_arg            = dev;

    TUYA_CALL_ERR_RETURN(tkl_mipi_csi_init(&tkl_cfg));
    TUYA_CALL_ERR_RETURN(tkl_mipi_csi_start());

    dev->is_started = TRUE;

    return OPRT_OK;
}

static OPERATE_RET __mipi_csi_close(TDD_CAMERA_DEV_HANDLE_T device)
{
    OPERATE_RET     rt  = OPRT_OK;
    MIPI_CSI_DEV_T *dev = (MIPI_CSI_DEV_T *)device;

    if (NULL == dev) {
        return OPRT_INVALID_PARM;
    }

    if (FALSE == dev->is_started) {
        return OPRT_OK;
    }

    TUYA_CALL_ERR_RETURN(tkl_mipi_csi_stop());
    TUYA_CALL_ERR_RETURN(tkl_mipi_csi_deinit());

    dev->is_started = FALSE;

    return OPRT_OK;
}

static OPERATE_RET __mipi_csi_set_bitrate(TDD_CAMERA_DEV_HANDLE_T device, uint32_t kbps)
{
    MIPI_CSI_DEV_T *dev = (MIPI_CSI_DEV_T *)device;

    if (NULL == dev || 0 == kbps) {
        return OPRT_INVALID_PARM;
    }

    return tkl_mipi_csi_set_bitrate(kbps * 1000);
}

OPERATE_RET tdd_camera_mipi_csi_register(char *name, TDD_CAMERA_MIPI_CSI_CFG_T *cfg)
{
    OPERATE_RET           rt  = OPRT_OK;
    MIPI_CSI_DEV_T       *dev = NULL;
    TDD_CAMERA_INTFS_T    intfs;
    TDD_CAMERA_DEV_INFO_T dev_info;

    if (NULL == name || NULL == cfg) {
        return OPRT_INVALID_PARM;
    }

    if (NULL != sg_mipi_csi) {
        return OPRT_EXCEED_UPPER_LIMIT;
    }

    if (0 == cfg->sensor.width || 0 == cfg->sensor.height || 0 == cfg->sensor.fps) {
        return OPRT_INVALID_PARM;
    }

    if (cfg->ch2_enable && NULL == cfg->ch2.cb) {
        return OPRT_INVALID_PARM;
    }

    dev = (MIPI_CSI_DEV_T *)tal_malloc(sizeof(MIPI_CSI_DEV_T));
    if (NULL == dev) {
        return OPRT_MALLOC_FAILED;
    }
    memset(dev, 0, sizeof(MIPI_CSI_DEV_T));

    strncpy(dev->name, name, sizeof(dev->name) - 1);
    memcpy(&dev->cfg, cfg, sizeof(TDD_CAMERA_MIPI_CSI_CFG_T));

    memset(&dev_info, 0, sizeof(dev_info));
    dev_info.type       = TDL_CAMERA_DVP;
    dev_info.max_fps    = cfg->sensor.fps;
    dev_info.max_width  = cfg->sensor.width;
    dev_info.max_height = cfg->sensor.height;
    if (cfg->ch1_enable) {
        dev_info.supported_fmts |=
            (TUYA_FRAME_FMT_NV12 == cfg->ch1.format) ? TDL_CAMERA_FMT_NV12 : TDL_CAMERA_FMT_YUV422;
    }
    if (cfg->ch3_enable) {
        dev_info.supported_fmts |= TDL_CAMERA_FMT_H264;
    }
    dev_info.ext_pool = true;
    if (cfg->ch1_enable && cfg->ch1.format == TUYA_FRAME_FMT_YUYV) {
        dev_info.yuv_order = TUYA_YUV422_YUYV;
    }

    memset(&intfs, 0, sizeof(intfs));
    intfs.open        = __mipi_csi_open;
    intfs.close       = __mipi_csi_close;
    intfs.set_bitrate = __mipi_csi_set_bitrate;

    rt = tdl_camera_device_register(name, (TDD_CAMERA_DEV_HANDLE_T)dev, &intfs, &dev_info);
    if (OPRT_OK != rt) {
        tal_free(dev);
        return rt;
    }

    sg_mipi_csi = dev;

    return OPRT_OK;
}

OPERATE_RET tdd_camera_mipi_csi_get_last_event(TUYA_CAMERA_EVENT_E *event)
{
    if (NULL == sg_mipi_csi || NULL == event) {
        return OPRT_INVALID_PARM;
    }

    *event = sg_mipi_csi->last_event;

    return OPRT_OK;
}

OPERATE_RET tdd_camera_mipi_csi_set_mirror_flip(BOOL_T hmirror, BOOL_T vflip)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_set_mirror_flip(hmirror, vflip);
}

OPERATE_RET tdd_camera_mipi_csi_get_mirror_flip(BOOL_T *hmirror, BOOL_T *vflip)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_get_mirror_flip(hmirror, vflip);
}

OPERATE_RET tdd_camera_mipi_csi_set_pp(TUYA_CAMERA_FRAME_CHANNEL_E channel, uint16_t width, uint16_t height)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_set_pp(channel, width, height);
}

OPERATE_RET tdd_camera_mipi_csi_set_gop(uint32_t gop)
{
    if (NULL == sg_mipi_csi) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_set_gop(gop);
}

OPERATE_RET tdd_camera_mipi_csi_force_idr(VOID_T)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_force_idr();
}

OPERATE_RET tdd_camera_mipi_csi_set_osd(TUYA_CAMERA_FRAME_CHANNEL_E channel, CONST TUYA_OSD_T *osd)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_set_osd(channel, osd);
}

OPERATE_RET tdd_camera_mipi_csi_get_exposure_luminance(uint32_t *luminance)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_get_exposure_luminance(luminance);
}

OPERATE_RET tdd_camera_mipi_csi_set_color_to_gray(BOOL_T enable)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_set_color_to_gray(enable);
}

OPERATE_RET tdd_camera_mipi_csi_cancel_channel(TUYA_CAMERA_FRAME_CHANNEL_E channel)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_cancel_channel(channel);
}

OPERATE_RET tdd_camera_mipi_csi_resume_channel(TUYA_CAMERA_FRAME_CHANNEL_E channel)
{
    if (NULL == sg_mipi_csi || FALSE == sg_mipi_csi->is_started) {
        return OPRT_COM_ERROR;
    }

    return tkl_mipi_csi_resume_channel(channel);
}
