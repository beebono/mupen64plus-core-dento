/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 *   Mupen64plus - netplay.h                                               *
 *   Mupen64Plus homepage: https://mupen64plus.org/                        *
 *   Copyright (C) 2020 loganmc10                                          *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.          *
 * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#ifndef __NETPLAY_H__
#define __NETPLAY_H__

#include "device/r4300/cp0.h"
#include "device/pif/pif.h"
#include "main/util.h"

/* 1: upstream (simple64). 0x504F0001: pow2, the settings exchange carries the core fork's timing settings, the RTC
 * base, the ROM's MD5 and a build id (struct netplay_settings); not compatible with servers built for version 1. */
#define NETPLAY_CORE_VERSION 0x504F0001

/* What player 1 sends and the other players adopt (or check) before the game starts. */
struct netplay_settings {
    uint32_t count_per_op;
    uint32_t count_per_op_denom_pot;
    uint32_t disable_extra_mem;
    int32_t si_dma_duration;
    uint32_t emumode;
    int32_t no_compiled_jump;
    /* the core fork's timing (docs/core.md); the adaptive ranges are off during netplay, so the minimums are the values */
    uint32_t rsp_resume_delay;
    uint32_t rsp_gfx_task_delay;
    uint32_t rdp_full_sync_delay;
    uint32_t rdp_clock_scale;      /* permille */
    int64_t rtc_base;              /* player 1's wall clock at start; the cart / 64DD RTC runs from it in emulated time */
    char rom_md5[32];              /* checked, not adopted */
    uint64_t build_id;             /* checked, not adopted */
};

struct netplay_event {
    uint32_t buttons;
    uint8_t plugin;
    uint32_t count;
    struct netplay_event* next;
};

struct controller_input_compat;

#ifdef M64P_NETPLAY

m64p_error netplay_start(const char* host, int port);
m64p_error netplay_stop();
uint8_t netplay_register_player(uint8_t player, uint8_t plugin, uint8_t rawdata, uint32_t reg_id);
int netplay_lag();
void netplay_set_controller(uint8_t player);
int netplay_is_init();
int netplay_get_controller(uint8_t player);
file_status_t netplay_read_storage(const char *filename, void *data, size_t size);
int netplay_sync_settings(struct netplay_settings *s);
int64_t netplay_rtc_time(unsigned int vi_rate);
uint64_t netplay_build_id(void);
void netplay_check_sync(struct cp0* cp0);
int netplay_next_controller();
void netplay_read_registration(struct controller_input_compat* cin_compats);
void netplay_update_input(struct pif* pif);
m64p_error netplay_send_config(char* data, int size);
m64p_error netplay_receive_config(char* data, int size);

#else

static osal_inline m64p_error netplay_start(const char* host, int port)
{
    return M64ERR_INCOMPATIBLE;
}

static osal_inline m64p_error netplay_stop()
{
    return M64ERR_INCOMPATIBLE;
}

static osal_inline uint8_t netplay_register_player(uint8_t player, uint8_t plugin, uint8_t rawdata, uint32_t reg_id)
{
    return 0;
}

static osal_inline int netplay_lag()
{
    return 0;
}

static osal_inline void netplay_set_controller(uint8_t player)
{
}

static osal_inline int netplay_is_init()
{
    return 0;
}

static osal_inline int netplay_get_controller(uint8_t player)
{
    return 0;
}

static osal_inline file_status_t netplay_read_storage(const char *filename, void *data, size_t size)
{
    return 0;
}

static osal_inline int netplay_sync_settings(struct netplay_settings *s)
{
    return 0;
}

static osal_inline int64_t netplay_rtc_time(unsigned int vi_rate)
{
    return 0;
}

static osal_inline uint64_t netplay_build_id(void)
{
    return 0;
}

static osal_inline void netplay_check_sync(struct cp0* cp0)
{
}

static osal_inline int netplay_next_controller()
{
    return 0;
}

static osal_inline void netplay_read_registration(struct controller_input_compat* cin_compats)
{
}

static osal_inline void netplay_update_input(struct pif* pif)
{
}

static osal_inline void netplay_set_plugin(uint8_t control_id, uint8_t plugin)
{
}

static osal_inline m64p_error netplay_send_config(char* data, int size)
{
    return M64ERR_INCOMPATIBLE;
}

static osal_inline m64p_error netplay_receive_config(char* data, int size)
{
    return M64ERR_INCOMPATIBLE;
}

#endif

#endif
