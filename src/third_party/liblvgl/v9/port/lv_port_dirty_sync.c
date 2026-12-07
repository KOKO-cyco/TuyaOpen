#include <string.h>

#include "lv_port_disp_internal.h"

#if !defined(ENABLE_LVGL_PARTIAL_FLUSH) || (ENABLE_LVGL_PARTIAL_FLUSH != 1)

#include "lv_port_dirty_sync.h"

#if defined(ENABLE_DMA2D) && (ENABLE_DMA2D == 1)
#include "tal_dma2d.h"
#endif

void lv_port_dirty_sync_reset(LV_PORT_DIRTY_SYNC_T *sync)
{
    if (NULL == sync) {
        return;
    }

    sync->has_dirty = false;
    sync->dirty.x1  = 0;
    sync->dirty.y1  = 0;
    sync->dirty.x2  = -1;
    sync->dirty.y2  = -1;
}

void lv_port_dirty_sync_union(LV_PORT_DIRTY_SYNC_T *sync, const lv_area_t *area, uint16_t width, uint16_t height)
{
    lv_area_t clip;

    if (NULL == sync || NULL == area || 0 == width || 0 == height) {
        return;
    }

    clip = *area;
    if (clip.x1 < 0) {
        clip.x1 = 0;
    }
    if (clip.y1 < 0) {
        clip.y1 = 0;
    }
    if (clip.x2 > (lv_coord_t)width - 1) {
        clip.x2 = (lv_coord_t)width - 1;
    }
    if (clip.y2 > (lv_coord_t)height - 1) {
        clip.y2 = (lv_coord_t)height - 1;
    }
    if (clip.x1 > clip.x2 || clip.y1 > clip.y2) {
        return;
    }

    if (false == sync->has_dirty) {
        sync->dirty     = clip;
        sync->has_dirty = true;
        return;
    }

    if (clip.x1 < sync->dirty.x1) {
        sync->dirty.x1 = clip.x1;
    }
    if (clip.y1 < sync->dirty.y1) {
        sync->dirty.y1 = clip.y1;
    }
    if (clip.x2 > sync->dirty.x2) {
        sync->dirty.x2 = clip.x2;
    }
    if (clip.y2 > sync->dirty.y2) {
        sync->dirty.y2 = clip.y2;
    }
}

static void __dirty_sync_cpu_copy(TDL_DISP_FRAME_BUFF_T *dst_fb, TDL_DISP_FRAME_BUFF_T *src_fb, const lv_area_t *area)
{
    uint8_t  per_pixel_byte = (tdl_disp_get_fmt_bpp(src_fb->fmt) + 7) / 8;
    int32_t  width          = lv_area_get_width(area);
    uint32_t src_offset     = ((uint32_t)area->y1 * src_fb->width + area->x1) * per_pixel_byte;
    uint32_t dst_offset     = ((uint32_t)area->y1 * dst_fb->width + area->x1) * per_pixel_byte;
    uint8_t *src            = src_fb->frame + src_offset;
    uint8_t *dst            = dst_fb->frame + dst_offset;
    int32_t  y;

    for (y = area->y1; y <= area->y2; y++) {
        memcpy(dst, src, (uint32_t)width * per_pixel_byte);
        src += (uint32_t)src_fb->width * per_pixel_byte;
        dst += (uint32_t)dst_fb->width * per_pixel_byte;
    }
}

#if defined(ENABLE_DMA2D) && (ENABLE_DMA2D == 1)
static void __dirty_sync_dma2d_copy(void *dma2d_hdl, TDL_DISP_FRAME_BUFF_T *dst_fb, TDL_DISP_FRAME_BUFF_T *src_fb,
                                    const lv_area_t *area)
{
    TKL_DMA2D_FRAME_INFO_T in_frame  = {0};
    TKL_DMA2D_FRAME_INFO_T out_frame = {0};
    int32_t                w         = lv_area_get_width(area);
    int32_t                h         = lv_area_get_height(area);

    if (TUYA_PIXEL_FMT_RGB565 == src_fb->fmt) {
        in_frame.type  = TUYA_FRAME_FMT_RGB565;
        out_frame.type = TUYA_FRAME_FMT_RGB565;
    } else {
        in_frame.type  = TUYA_FRAME_FMT_RGB888;
        out_frame.type = TUYA_FRAME_FMT_RGB888;
    }

    in_frame.width       = src_fb->width;
    in_frame.height      = src_fb->height;
    in_frame.pbuf        = (CHAR_T *)src_fb->frame;
    in_frame.axis.x_axis = area->x1;
    in_frame.axis.y_axis = area->y1;
    in_frame.width_cp    = (UINT16_T)w;
    in_frame.height_cp   = (UINT16_T)h;

    out_frame.width       = dst_fb->width;
    out_frame.height      = dst_fb->height;
    out_frame.pbuf        = (CHAR_T *)dst_fb->frame;
    out_frame.axis.x_axis = area->x1;
    out_frame.axis.y_axis = area->y1;
    out_frame.width_cp    = (UINT16_T)w;
    out_frame.height_cp   = (UINT16_T)h;

    tal_dma2d_memcpy((TAL_DMA2D_HANDLE_T)dma2d_hdl, &in_frame, &out_frame);
    tal_dma2d_wait_finish((TAL_DMA2D_HANDLE_T)dma2d_hdl, 1000);
}
#endif

OPERATE_RET lv_port_dirty_sync_apply(LV_PORT_DIRTY_SYNC_T *sync, TDL_DISP_DEV_INFO_T *dev_info,
                                     TDL_DISP_FRAME_BUFF_T *dst_fb, TDL_DISP_FRAME_BUFF_T *src_fb, void *dma2d_hdl)
{
    lv_area_t area;

    if (NULL == sync || NULL == dev_info || NULL == dst_fb || NULL == src_fb) {
        return OPRT_INVALID_PARM;
    }

    if (false == sync->has_dirty) {
        return OPRT_OK;
    }

    area = sync->dirty;
    if (area.x2 > (lv_coord_t)dev_info->width - 1) {
        area.x2 = (lv_coord_t)dev_info->width - 1;
    }
    if (area.y2 > (lv_coord_t)dev_info->height - 1) {
        area.y2 = (lv_coord_t)dev_info->height - 1;
    }
    if (area.x1 > area.x2 || area.y1 > area.y2) {
        lv_port_dirty_sync_reset(sync);
        return OPRT_OK;
    }

#if defined(ENABLE_DMA2D) && (ENABLE_DMA2D == 1)
    if (NULL != dma2d_hdl && (TUYA_PIXEL_FMT_RGB565 == src_fb->fmt || TUYA_PIXEL_FMT_RGB888 == src_fb->fmt)) {
        __dirty_sync_dma2d_copy(dma2d_hdl, dst_fb, src_fb, &area);
    } else
#endif
    {
        __dirty_sync_cpu_copy(dst_fb, src_fb, &area);
    }

    lv_port_dirty_sync_reset(sync);

    return OPRT_OK;
}

#endif /* !ENABLE_LVGL_PARTIAL_FLUSH */
