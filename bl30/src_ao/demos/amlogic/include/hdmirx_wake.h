/*
 * Copyright (C)2018 Amlogic, Inc. All rights reserved.
 *
 * All information contained herein is Amlogic confidential.
 *
 * This software is provided to you pursuant to Software License Agreement
 * (SLA) with Amlogic Inc ("Amlogic"). This software may be used
 * only in accordance with the terms of this agreement.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification is strictly prohibited without prior written permission from
 * Amlogic.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef _HDMIRX_WAKE_H_
#define _HDMIRX_WAKE_H_

#ifndef INFO
#define INFO(fmt, args...) printf("[%s] " fmt "\n", __func__, ##args)
#endif
#define TOP_EDID_RAM_OVR0_DATA    ((volatile uint32_t *)(0xfe398000 + (0x016 << 2)))
#define TOP_EDID_RAM_OVR0_DATA_T3X    ((volatile uint32_t *)(0xfe399800 + (0x016 << 2)))
#define TOP_EDID_RAM_OVR0_DATA_T5W    ((volatile uint32_t *)(0xff688000 + (0x016 << 2)))
#define TOP_EDID_RAM_OVR0_DATA_T5    ((volatile uint32_t *)(0xff618000 + (0x016 << 2)))
void hdmirx_GpioIRQRegister(void);
void hdmirx_GpioIRQFree(void);
#endif
