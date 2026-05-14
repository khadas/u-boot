/* SPDX-License-Identifier: (GPL-2.0+ OR MIT) */
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#ifdef DOS_REGISTER_H
#else
#define DOS_REGISTER_H


//
// Reading file:  ./dos_param.h
//
//------------------------------------------------------------------------------
// Define all modules' base address under DOS
// APB allocation from 32'hd0050000
//------------------------------------------------------------------------------
//`define APB_DOS_VDEC2_ADDR_OFFSET       6'h20 // VDEC 2   // Share with HEVC2
//`define APB_DOS_HEVC2_ADDR_OFFSET       6'h20 // HEVC 2   // Share with VDEC2
// Define base address for VDEC module under DOS:
//  DOS_VDEC_ASSIST_BASE_ADDR       14'h0000
//  DOS_VDEC_MDEC_BASE_ADDR         14'h0900
//  DOS_VDEC_VLD_BASE_ADDR          14'h0c00
//  DOS_VDEC_IQIDCT_BASE_ADDR       14'h0e00
//  DOS_VDEC_VCPU_BASE_ADDR         14'h0300
//  DOS_VDEC_RESERVED_BASE_ADDR     14'h0f00 // Do not use this offset
// Define base address for DOS top-level register module:
//  DOS_TOP_BASE_ADDR               14'h3f00
//------------------------------------------------------------------------------
// VDEC_ASSIST module level register offset
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_ASSIST_CBUS_BASE = 0x14
// -----------------------------------------------
#define VDEC_ASSIST_MMC_CTRL0                      ((0x1401  << 2) + 0xfe320000)
#define VDEC_ASSIST_MMC_CTRL1                      ((0x1402  << 2) + 0xfe320000)
#define VDEC_ASSIST_MMC_CTRL2                      ((0x1403  << 2) + 0xfe320000)
#define VDEC_ASSIST_MMC_CTRL3                      ((0x1404  << 2) + 0xfe320000)
// bit[11]  canvas_blk32_wr
// bit[10]  canvas_blk32
// bit[9]   Reserved
// bit[8]   canvas_index_wr
// bit[7:0] canvas_index
#define VDEC_ASSIST_CANVAS_BLK32                   ((0x1405  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT0                      ((0x1425  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT1                      ((0x1426  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT2                      ((0x1427  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT3                      ((0x1428  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT4                      ((0x1429  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT5                      ((0x142a  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT6                      ((0x142b  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT7                      ((0x142c  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT8                      ((0x142d  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INT9                      ((0x142e  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTA                      ((0x142f  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTB                      ((0x1430  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTC                      ((0x1431  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTD                      ((0x1432  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTE                      ((0x1433  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR1_INTF                      ((0x1434  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT0                      ((0x1435  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT1                      ((0x1436  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT2                      ((0x1437  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT3                      ((0x1438  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT4                      ((0x1439  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT5                      ((0x143a  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT6                      ((0x143b  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT7                      ((0x143c  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT8                      ((0x143d  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INT9                      ((0x143e  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTA                      ((0x143f  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTB                      ((0x1440  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTC                      ((0x1441  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTD                      ((0x1442  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTE                      ((0x1443  << 2) + 0xfe320000)
#define VDEC_ASSIST_AMR2_INTF                      ((0x1444  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBX_SSEL                       ((0x1445  << 2) + 0xfe320000)
// write - request disable to each of 16 channels
// read  - disable status of each of 16 channels ( 1 - disabled)
#define VDEC_ASSIST_DBUS_DISABLE                   ((0x1446  << 2) + 0xfe320000)
// support up to 15 configurable high 2-bits according to id
// 8 bits for one set - {high-bits[1:0], id[5:0]}
// bit[7:0] of VDEC_AXI34_CONFIG_0 is special for default and rw control
// bit[7:6] default wr high 2bits ( For no match found id)
// bit[5:4] default rd high 2bits ( For no match found id)
// bit[3:2] config[3:2] if write only
// bit[1:0] config[1:0] if read only
#define VDEC_AXI34_CONFIG_0                        ((0x1450  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_1                        ((0x1451  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_2                        ((0x1452  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_3                        ((0x1453  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_4                        ((0x1454  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_5                        ((0x1455  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_6                        ((0x1456  << 2) + 0xfe320000)
#define VDEC_AXI34_CONFIG_7                        ((0x1457  << 2) + 0xfe320000)
#define VDEC_ASSIST_TIMER0_LO                      ((0x1460  << 2) + 0xfe320000)
#define VDEC_ASSIST_TIMER0_HI                      ((0x1461  << 2) + 0xfe320000)
#define VDEC_ASSIST_TIMER1_LO                      ((0x1462  << 2) + 0xfe320000)
#define VDEC_ASSIST_TIMER1_HI                      ((0x1463  << 2) + 0xfe320000)
#define VDEC_ASSIST_DMA_INT                        ((0x1464  << 2) + 0xfe320000)
#define VDEC_ASSIST_DMA_INT_MSK                    ((0x1465  << 2) + 0xfe320000)
#define VDEC_ASSIST_DMA_INT2                       ((0x1466  << 2) + 0xfe320000)
#define VDEC_ASSIST_DMA_INT_MSK2                   ((0x1467  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX0_IRQ_REG                  ((0x1470  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX0_CLR_REG                  ((0x1471  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX0_MASK                     ((0x1472  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX0_FIQ_SEL                  ((0x1473  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX1_IRQ_REG                  ((0x1474  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX1_CLR_REG                  ((0x1475  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX1_MASK                     ((0x1476  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX1_FIQ_SEL                  ((0x1477  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX2_IRQ_REG                  ((0x1478  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX2_CLR_REG                  ((0x1479  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX2_MASK                     ((0x147a  << 2) + 0xfe320000)
#define VDEC_ASSIST_MBOX2_FIQ_SEL                  ((0x147b  << 2) + 0xfe320000)
//------------------------------------------------------------------------------
// VDEC2_ASSIST module level register offset
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC2_ASSIST_CBUS_BASE = 0x00
// -----------------------------------------------
#define VDEC2_ASSIST_MMC_CTRL0                     ((0x0001  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MMC_CTRL1                     ((0x0002  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT0                     ((0x0025  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT1                     ((0x0026  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT2                     ((0x0027  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT3                     ((0x0028  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT4                     ((0x0029  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT5                     ((0x002a  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT6                     ((0x002b  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT7                     ((0x002c  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT8                     ((0x002d  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INT9                     ((0x002e  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTA                     ((0x002f  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTB                     ((0x0030  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTC                     ((0x0031  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTD                     ((0x0032  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTE                     ((0x0033  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR1_INTF                     ((0x0034  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT0                     ((0x0035  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT1                     ((0x0036  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT2                     ((0x0037  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT3                     ((0x0038  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT4                     ((0x0039  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT5                     ((0x003a  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT6                     ((0x003b  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT7                     ((0x003c  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT8                     ((0x003d  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INT9                     ((0x003e  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTA                     ((0x003f  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTB                     ((0x0040  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTC                     ((0x0041  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTD                     ((0x0042  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTE                     ((0x0043  << 2) + 0xfe320000)
#define VDEC2_ASSIST_AMR2_INTF                     ((0x0044  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBX_SSEL                      ((0x0045  << 2) + 0xfe320000)
#define VDEC2_ASSIST_TIMER0_LO                     ((0x0060  << 2) + 0xfe320000)
#define VDEC2_ASSIST_TIMER0_HI                     ((0x0061  << 2) + 0xfe320000)
#define VDEC2_ASSIST_TIMER1_LO                     ((0x0062  << 2) + 0xfe320000)
#define VDEC2_ASSIST_TIMER1_HI                     ((0x0063  << 2) + 0xfe320000)
#define VDEC2_ASSIST_DMA_INT                       ((0x0064  << 2) + 0xfe320000)
#define VDEC2_ASSIST_DMA_INT_MSK                   ((0x0065  << 2) + 0xfe320000)
#define VDEC2_ASSIST_DMA_INT2                      ((0x0066  << 2) + 0xfe320000)
#define VDEC2_ASSIST_DMA_INT_MSK2                  ((0x0067  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX0_IRQ_REG                 ((0x0070  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX0_CLR_REG                 ((0x0071  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX0_MASK                    ((0x0072  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX0_FIQ_SEL                 ((0x0073  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX1_IRQ_REG                 ((0x0074  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX1_CLR_REG                 ((0x0075  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX1_MASK                    ((0x0076  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX1_FIQ_SEL                 ((0x0077  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX2_IRQ_REG                 ((0x0078  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX2_CLR_REG                 ((0x0079  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX2_MASK                    ((0x007a  << 2) + 0xfe320000)
#define VDEC2_ASSIST_MBOX2_FIQ_SEL                 ((0x007b  << 2) + 0xfe320000)
//------------------------------------------------------------------------------
// HCODEC_ASSIST module level register offset
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_ASSIST_CBUS_BASE = 0x00
// -----------------------------------------------
#define HCODEC_ASSIST_MMC_CTRL0                    ((0x1001  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MMC_CTRL1                    ((0x1002  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MMC_CTRL2                    ((0x1003  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MMC_CTRL3                    ((0x1004  << 2) + 0xfe320000)
// bit[11]  canvas_blk32_wr
// bit[10]  canvas_blk32
// bit[9]   Reserved
// bit[8]   canvas_index_wr
// bit[7:0] canvas_index
#define HCODEC_ASSIST_CANVAS_BLK32                 ((0x1005  << 2) + 0xfe320000)
//cfg_soft_rst = mfdin_reg0_crst[0]; // Soft Reset
//cfg_cg_cfe   = mfdin_reg0_crst[1]; // Clock Gating Forcing Enable
//cfg_dbuf_rst = mfdin_reg0_crst[2]; // Reset DBUF information
#define HCODEC_MFDIN_REG0_CRST                     ((0x1008  << 2) + 0xfe320000)
//cfg_iformat       = mfdin_reg1_ctrl[3:0]; // Data In Format: 0 :CANVAS 422 YCbCr<-one canvas,
                                                     //        1 :CANVAS 444 YCbCr(or RGB)<-one canvas,
                                                     //        2 :CANVAS 420 Y<-one CrCb<-one (NV21)
                                                     //        3 :CANVAS 420 Y<-one CbCr<-one (NV12)
                                                     //        4 :CANVAS 420 Y<-one Cb<-one Cr<-one
                                                     //        5 :CANVAS 444 Y<-one Cb<-one Cr<-one
                                                     //        6 : Reserved for other canvas mode
                                                     //        7 : should combine with cfg_ifmt_extra, for 10-12bits
                                                     //        8 :LINEAR RGB888 (24bit)
                                                     //        9 :LINEAR RGB565 (16bit)
                                                     //        10:LINEAR YUV422
                                                     //        11:LINEAR YUV420 (Note:Legacy mode not supported)
                                                     //        12~15: Reserved for other linear mode
//cfg_oformat       = mfdin_reg1_ctrl[5:4];  // Data Out Format: 0:420 1:422 2:444 3:reserved
//cfg_dsample_enable= mfdin_reg1_ctrl[6];    // Downsample Enable
//cfg_dsample_trunc = mfdin_reg1_ctrl[7];    // Downsample Addition Option: 0:Round 1:Truncated
//cfg_block_ysize   = mfdin_reg1_ctrl[8];    // 0:block-y-size=16, 1:block-y-size=8(for JPEG's efficiency)
//cfg_interp_enable = mfdin_reg1_ctrl[9];    // Chroma Interpolation Enable
//cfg_interp_mode   = mfdin_reg1_ctrl[11:10];// 0:average round 1:average truncated 2:repeat left 3:repeat right
//cfg_r2y_enable    = mfdin_reg1_ctrl[12];   // RGb->YUV Enable
//cfg_r2y_mode      = mfdin_reg1_ctrl[14:13];// RGb->YUV Mode
//cfg_rgb565_mode   = mfdin_reg1_ctrl[15];   // RGB565 mode: 0:fill zero in tail 1:fill zero in head
//cfg_ifmt_extra    = mfdin_reg1_ctrl[17:16];// when cfg_iformat==7,
                                             //        0: CANVAS 12bit 422, YCbCr<-one canvas{...Y1[11:0],C1[11:0],Y0[11:0],C0[11:0]}
                                             //        1: CANVAS 10bit 444, YCbCr<-one canvas{...2'b0,Y0[9:0],U0[9:0],V0[9:0]}
                                             //        2: CANVAS 10bit 422, YCbCr<-one canvas{...Y1[9:0],C1[9:0],Y0[9:0],C0[9:0]}
//cfg_reserved1     = mfdin_reg1_ctrl[18];   // Reserved
//cfg_nr_enable     = mfdin_reg1_ctrl[19];   // Noise Reduction Enable
//cfg_outofpic      = mfdin_reg1_ctrl[28:20];// Out Of Picture Control: [8]mode:0:extend 1:fixed, [7:0]fixed value
//cfg_rd_blktype    = mfdin_reg1_ctrl[30:29];// Block Type: 0:H264_I_PIC_ALL_4x4, 1:H264_P_PIC_Y_16x16_C_8x8, 2:JPEG_ALL_8x8, 3:Reserved
//cfg_rd_nonycintl  = mfdin_reg1_ctrl[31];   // 0:YC interleaved 1:YC non-interleaved(for JPEG)
#define HCODEC_MFDIN_REG1_CTRL                     ((0x1009  << 2) + 0xfe320000)
//mfdin_reg2: DEBUG Only Status
#define HCODEC_MFDIN_REG2_STAT                     ((0x100a  << 2) + 0xfe320000)
//cfg_canvas_index0  = mfdin_reg3_canv[7:0];  //canvas index 0
//cfg_canvas_index1  = mfdin_reg3_canv[15:8]; //canvas index 1
//cfg_canvas_index2  = mfdin_reg3_canv[23:16];//canvas index 2
//cfg_canv_idx0_bppx = mfdin_reg3_canv[25:24];//canvas bytes per pixel in x direction for index0, 0:half 1:1 2:2 3:3
//cfg_canv_idx1_bppx = mfdin_reg3_canv[27:26];//canvas bytes per pixel in x direction for index1, 0:half 1:1 2:2 3:3
//cfg_canv_idx0_bppy = mfdin_reg3_canv[29:28];//canvas bytes per pixel in y direction for index0, 0:half 1:1 2:2 3:3
//cfg_canv_idx1_bppy = mfdin_reg3_canv[31:30];//canvas bytes per pixel in y direction for index1, 0:half 1:1 2:2 3:3
#define HCODEC_MFDIN_REG3_CANV                     ((0x100b  << 2) + 0xfe320000)
//cfg_bytes_per_line  = mfdin_reg4_lnr0[15:0];  //linear Bytes per line
//cfg_linear_bytes4p  = mfdin_reg4_lnr0[17:16]; //linear (Bytes per pixel) - 1
//cfg_linear_dbl2line = mfdin_reg4_lnr0[18];    //linear double size for odd line
#define HCODEC_MFDIN_REG4_LNR0                     ((0x100c  << 2) + 0xfe320000)
//cfg_base_address    = mfdin_reg5_lnr1[31:0];  //linear base address
#define HCODEC_MFDIN_REG5_LNR1                     ((0x100d  << 2) + 0xfe320000)
//assign cfg_r2y_trunc     = mfdin_reg6_dcfg[9];   //RGb->YUV Addition Option: 0:Round 1:Truncated
//assign cfg_dma_ugt       = mfdin_reg6_dcfg[8];   //DMA Urgent
//assign cfg_dma_thread_id = mfdin_reg6_dcfg[7:6]; //DMA Thread ID
//assign cfg_dma_burst_num = mfdin_reg6_dcfg[5:0]; //DMA Burst Number
#define HCODEC_MFDIN_REG6_DCFG                     ((0x100e  << 2) + 0xfe320000)
//cfg_soft_cmd = mfdin_reg7_scmd; // Soft Command [28]selfcleared start,[27:14]dmb_x,[13:0]dmb_y
#define HCODEC_MFDIN_REG7_SCMD                     ((0x100f  << 2) + 0xfe320000)
//cfg_pic_xsize = mfdin_reg8_dmbl[23:12]; //pixel (x,y) at the beginning of last dmb in the picturem, picture x size
//cfg_pic_ysize = mfdin_reg8_dmbl[11:0];  //picture y size
#define HCODEC_MFDIN_REG8_DMBL                     ((0x1010  << 2) + 0xfe320000)
//cfg_endian = mfdin_reg9_endn; //Endian Control
#define HCODEC_MFDIN_REG9_ENDN                     ((0x1011  << 2) + 0xfe320000)
//cfg_canv_biasx = mfdin_rega_cav1[23:12]; //canvas bias address x
//cfg_canv_biasy = mfdin_rega_cav1[11:0];  //canvas bias address y
#define HCODEC_MFDIN_REGA_CAV1                     ((0x1012  << 2) + 0xfe320000)
//cfg_amp_en = mfdin_regb_ampc[24];      //Amplitude Enable
//cfg_amp_cy = mfdin_regb_ampc[23:16];   //Amplitude Coeff Y
//cfg_amp_cu = mfdin_regb_ampc[15:8];    //Amplitude Coeff U
//cfg_amp_cv = mfdin_regb_ampc[7:0];     //Amplitude Coeff V
#define HCODEC_MFDIN_REGB_AMPC                     ((0x1013  << 2) + 0xfe320000)
//cfg_mb_end = mfdin_regc_mblp; // Soft Command [28]mb end enable,[27:14]dmb_x,[13:0]dmb_y
#define HCODEC_MFDIN_REGC_MBLP                     ((0x1014  << 2) + 0xfe320000)
//       cfg_y_snr_en               = mfdin_reg0d[0];
//       cfg_y_snr_err_norm         = mfdin_reg0d[1];
// [3:0] cfg_y_snr_gau_bld_core     = mfdin_reg0d[5:2];
// [7:0] cfg_y_snr_gau_bld_ofst     = mfdin_reg0d[13:6];
// [5:0] cfg_y_snr_gau_bld_rate     = mfdin_reg0d[19:14];
// [5:0] cfg_y_snr_gau_alp0_min     = mfdin_reg0d[25:20];
// [5:0] cfg_y_snr_gau_alp0_max     = mfdin_reg0d[31:26];
#define HCODEC_MFDIN_REG0D                         ((0x1015  << 2) + 0xfe320000)
//       cfg_y_tnr_en               = mfdin_reg0e[0];
//       cfg_y_tnr_mc_en            = mfdin_reg0e[1];
//       cfg_y_tnr_txt_mode         = mfdin_reg0e[2];
// [3:0] cfg_y_tnr_mot_sad_margin   = mfdin_reg0e[6:3];
// [5:0] cfg_y_tnr_alpha_min        = mfdin_reg0e[12:7];
// [5:0] cfg_y_tnr_alpha_max        = mfdin_reg0e[18:13];
// [5:0] cfg_y_tnr_deghost_os       = mfdin_reg0e[24:19];
#define HCODEC_MFDIN_REG0E                         ((0x1016  << 2) + 0xfe320000)
// [3:0] cfg_y_tnr_mot_cortxt_rate  = mfdin_reg0f[3:0];
// [7:0] cfg_y_tnr_mot_distxt_ofst  = mfdin_reg0f[15:8];
// [3:0] cfg_y_tnr_mot_distxt_rate  = mfdin_reg0f[7:4];
// [7:0] cfg_y_tnr_mot_dismot_ofst  = mfdin_reg0f[23:16];
// [7:0] cfg_y_tnr_mot_frcsad_lock  = mfdin_reg0f[31:24];
#define HCODEC_MFDIN_REG0F                         ((0x1017  << 2) + 0xfe320000)
// [7:0] cfg_y_tnr_mot2alp_frc_gain = mfdin_reg10[7:0];
// [7:0] cfg_y_tnr_mot2alp_nrm_gain = mfdin_reg10[15:8];
// [7:0] cfg_y_tnr_mot2alp_dis_gain = mfdin_reg10[23:16];
// [5:0] cfg_y_tnr_mot2alp_dis_ofst = mfdin_reg10[29:24];
#define HCODEC_MFDIN_REG10                         ((0x1018  << 2) + 0xfe320000)
// [7:0] cfg_y_bld_beta2alp_rate    = mfdin_reg11[7:0];
// [5:0] cfg_y_bld_beta_min         = mfdin_reg11[13:8];
// [5:0] cfg_y_bld_beta_max         = mfdin_reg11[19:14];
#define HCODEC_MFDIN_REG11                         ((0x1019  << 2) + 0xfe320000)
// REG12~16 for Chroma, same as Luma
#define HCODEC_MFDIN_REG12                         ((0x101a  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG13                         ((0x101b  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG14                         ((0x101c  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG15                         ((0x101d  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG16                         ((0x101e  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG17                         ((0x101f  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG18                         ((0x1020  << 2) + 0xfe320000)
#define HCODEC_MFDIN_REG19                         ((0x1021  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT0                    ((0x1025  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT1                    ((0x1026  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT2                    ((0x1027  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT3                    ((0x1028  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT4                    ((0x1029  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT5                    ((0x102a  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT6                    ((0x102b  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT7                    ((0x102c  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT8                    ((0x102d  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INT9                    ((0x102e  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTA                    ((0x102f  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTB                    ((0x1030  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTC                    ((0x1031  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTD                    ((0x1032  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTE                    ((0x1033  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR1_INTF                    ((0x1034  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT0                    ((0x1035  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT1                    ((0x1036  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT2                    ((0x1037  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT3                    ((0x1038  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT4                    ((0x1039  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT5                    ((0x103a  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT6                    ((0x103b  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT7                    ((0x103c  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT8                    ((0x103d  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INT9                    ((0x103e  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTA                    ((0x103f  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTB                    ((0x1040  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTC                    ((0x1041  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTD                    ((0x1042  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTE                    ((0x1043  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AMR2_INTF                    ((0x1044  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBX_SSEL                     ((0x1045  << 2) + 0xfe320000)
#define HCODEC_ASSIST_TIMER0_LO                    ((0x1060  << 2) + 0xfe320000)
#define HCODEC_ASSIST_TIMER0_HI                    ((0x1061  << 2) + 0xfe320000)
#define HCODEC_ASSIST_TIMER1_LO                    ((0x1062  << 2) + 0xfe320000)
#define HCODEC_ASSIST_TIMER1_HI                    ((0x1063  << 2) + 0xfe320000)
#define HCODEC_ASSIST_DMA_INT                      ((0x1064  << 2) + 0xfe320000)
#define HCODEC_ASSIST_DMA_INT_MSK                  ((0x1065  << 2) + 0xfe320000)
#define HCODEC_ASSIST_DMA_INT2                     ((0x1066  << 2) + 0xfe320000)
#define HCODEC_ASSIST_DMA_INT_MSK2                 ((0x1067  << 2) + 0xfe320000)
// bit[7:6]   awaddr_axi_vlc_prefix
// bit[5:4]   araddr_axi_mfdin_prefix
// bit[3:2]   vcpu_lmem_dma_prefix
// bit[1:0]   vcpu_imem_dma_prefix
#define HCODEC_AXI34_CONFIG_0                      ((0x1068  << 2) + 0xfe320000)
#define HCODEC_AXI34_CONFIG_1                      ((0x1069  << 2) + 0xfe320000)
#define HCODEC_AXI34_CONFIG_2                      ((0x106a  << 2) + 0xfe320000)
#define HCODEC_AXI34_CONFIG_3                      ((0x106b  << 2) + 0xfe320000)
#define HCODEC_AXI34_CONFIG_4                      ((0x106c  << 2) + 0xfe320000)
#define HCODEC_AXI34_CONFIG_5                      ((0x106d  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AXIADDR_PREFIX               ((0x106e  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX0_IRQ_REG                ((0x1070  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX0_CLR_REG                ((0x1071  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX0_MASK                   ((0x1072  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX0_FIQ_SEL                ((0x1073  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX1_IRQ_REG                ((0x1074  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX1_CLR_REG                ((0x1075  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX1_MASK                   ((0x1076  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX1_FIQ_SEL                ((0x1077  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX2_IRQ_REG                ((0x1078  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX2_CLR_REG                ((0x1079  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX2_MASK                   ((0x107a  << 2) + 0xfe320000)
#define HCODEC_ASSIST_MBOX2_FIQ_SEL                ((0x107b  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AXI_CTRL                     ((0x107c  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AXI_STATUS                   ((0x107d  << 2) + 0xfe320000)
#define HCODEC_ASSIST_AXI_SETTING_VLC              ((0x107e  << 2) + 0xfe320000)
//------------------------------------------------------------------------------
// MDEC module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  mdec_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_MDEC_CBUS_BASE = 0x15
// -----------------------------------------------
#define MC_CTRL_REG                                ((0x1500  << 2) + 0xfe320000)
#define MC_MB_INFO                                 ((0x1501  << 2) + 0xfe320000)
#define MC_PIC_INFO                                ((0x1502  << 2) + 0xfe320000)
#define MC_HALF_PEL_ONE                            ((0x1503  << 2) + 0xfe320000)
#define MC_HALF_PEL_TWO                            ((0x1504  << 2) + 0xfe320000)
#define POWER_CTL_MC                               ((0x1505  << 2) + 0xfe320000)
#define MC_CMD                                     ((0x1506  << 2) + 0xfe320000)
#define MC_CTRL0                                   ((0x1507  << 2) + 0xfe320000)
#define MC_PIC_W_H                                 ((0x1508  << 2) + 0xfe320000)
#define MC_STATUS0                                 ((0x1509  << 2) + 0xfe320000)
#define MC_STATUS1                                 ((0x150a  << 2) + 0xfe320000)
#define MC_CTRL1                                   ((0x150b  << 2) + 0xfe320000)
#define MC_MIX_RATIO0                              ((0x150c  << 2) + 0xfe320000)
#define MC_MIX_RATIO1                              ((0x150d  << 2) + 0xfe320000)
#define MC_DP_MB_XY                                ((0x150e  << 2) + 0xfe320000)
#define MC_OM_MB_XY                                ((0x150f  << 2) + 0xfe320000)
#define PSCALE_RST                                 ((0x1510  << 2) + 0xfe320000)
#define PSCALE_CTRL                                ((0x1511  << 2) + 0xfe320000)
#define PSCALE_PICI_W                              ((0x1512  << 2) + 0xfe320000)
#define PSCALE_PICI_H                              ((0x1513  << 2) + 0xfe320000)
#define PSCALE_PICO_W                              ((0x1514  << 2) + 0xfe320000)
#define PSCALE_PICO_H                              ((0x1515  << 2) + 0xfe320000)
#define PSCALE_PICO_START_X                        ((0x1516  << 2) + 0xfe320000)
#define PSCALE_PICO_START_Y                        ((0x1517  << 2) + 0xfe320000)
#define PSCALE_DUMMY                               ((0x1518  << 2) + 0xfe320000)
#define PSCALE_FILT0_COEF0                         ((0x1519  << 2) + 0xfe320000)
#define PSCALE_FILT0_COEF1                         ((0x151a  << 2) + 0xfe320000)
#define PSCALE_CMD_CTRL                            ((0x151b  << 2) + 0xfe320000)
#define PSCALE_CMD_BLK_X                           ((0x151c  << 2) + 0xfe320000)
#define PSCALE_CMD_BLK_Y                           ((0x151d  << 2) + 0xfe320000)
#define PSCALE_STATUS                              ((0x151e  << 2) + 0xfe320000)
#define PSCALE_BMEM_ADDR                           ((0x151f  << 2) + 0xfe320000)
#define PSCALE_BMEM_DAT                            ((0x1520  << 2) + 0xfe320000)
#define PSCALE_DRAM_BUF_CTRL                       ((0x1521  << 2) + 0xfe320000)
#define PSCALE_MCMD_CTRL                           ((0x1522  << 2) + 0xfe320000)
#define PSCALE_MCMD_XSIZE                          ((0x1523  << 2) + 0xfe320000)
#define PSCALE_MCMD_YSIZE                          ((0x1524  << 2) + 0xfe320000)
#define PSCALE_RBUF_START_BLKX                     ((0x1525  << 2) + 0xfe320000)
#define PSCALE_RBUF_START_BLKY                     ((0x1526  << 2) + 0xfe320000)
//`define PSCALE_RBUF_MB_WIDTH   8'h27
#define PSCALE_PICO_SHIFT_XY                       ((0x1528  << 2) + 0xfe320000)
#define PSCALE_CTRL1                               ((0x1529  << 2) + 0xfe320000)
//Bit 15, wmask enable
//Bit 14:13, filt0 srckey_less,
//Bit 12:11, filt1 srckey_less, in the case of the interpolated data is equal distance to
//key data and normal data, 00: select normal data, 01: select right data, 10: select key data
//Bit 10:9, srckey mode, 00: equal, 01: less than or equal, 10: great than or equal
//Bit 8, src key enable
//Bit 7:0, y src key
#define PSCALE_SRCKEY_CTRL0                        ((0x152a  << 2) + 0xfe320000)
//Bit 15:8, cb src key
//Bit 7:0, cr src key
#define PSCALE_SRCKEY_CTRL1                        ((0x152b  << 2) + 0xfe320000)
//Bit 22:16 canvas_rd_addr2
//Bit 14:8 canvas_rd_addr1
//Bit 6:0 canvas_rd_addr1
#define PSCALE_CANVAS_RD_ADDR                      ((0x152c  << 2) + 0xfe320000)
//Bit 22:16 canvas_wr_addr2
//Bit 14:8 canvas_wr_addr1
//Bit 6:0 canvas_wr_addr1
#define PSCALE_CANVAS_WR_ADDR                      ((0x152d  << 2) + 0xfe320000)
//bit 13:8 pscale thread ID and token
//bit 7 disable write response count adding to busy bit
//bit 5:0  pscale prearbiter burst num
#define PSCALE_CTRL2                               ((0x152e  << 2) + 0xfe320000)
//   31 - use_omem_mb_xy_auto
//23:16 - omem_max_mb_x
//15:8  - omem_mb_y_auto
// 7:0  - omem_mb_x_auto
#define HDEC_MC_OMEM_AUTO                          ((0x1530  << 2) + 0xfe320000)
#define HDEC_MC_MBRIGHT_IDX                        ((0x1531  << 2) + 0xfe320000)
#define HDEC_MC_MBRIGHT_RD                         ((0x1532  << 2) + 0xfe320000)
// crc check
#define VDEC_MC_CRC_CTL                            ((0x1533  << 2) + 0xfe320000)
#define VDEC_MC_CRC_SEED                           ((0x1534  << 2) + 0xfe320000)
#define VDEC_MC_CRC                                ((0x1535  << 2) + 0xfe320000)
#define VDEC_DBLK_CRC_CTL                          ((0x1536  << 2) + 0xfe320000)
#define VDEC_DBLK_CRC_SEED                         ((0x1537  << 2) + 0xfe320000)
#define VDEC_DBLK_CRC                              ((0x1538  << 2) + 0xfe320000)
#define VDEC_PICDC_EXTIF_CRC_CTL                   ((0x1539  << 2) + 0xfe320000)
#define VDEC_PICDC_EXTIF_CRC_SEED                  ((0x153a  << 2) + 0xfe320000)
#define VDEC_PICDC_EXTIF_CRC                       ((0x153b  << 2) + 0xfe320000)
#define VDEC_PSC_IQITCAV_CRC_CTL                   ((0x153c  << 2) + 0xfe320000)
#define VDEC_PSC_IQITCAV_CRC_SEED                  ((0x153d  << 2) + 0xfe320000)
#define VDEC_PSC_IQITCAV_CRC                       ((0x153e  << 2) + 0xfe320000)
#define MC_MPORT_CTRL                              ((0x1540  << 2) + 0xfe320000)
#define MC_MPORT_DAT                               ((0x1541  << 2) + 0xfe320000)
#define MC_WT_PRED_CTRL                            ((0x1542  << 2) + 0xfe320000)
#define MC_MBBOT_ST_EVEN_ADDR                      ((0x1544  << 2) + 0xfe320000)
#define MC_MBBOT_ST_ODD_ADDR                       ((0x1545  << 2) + 0xfe320000)
#define MC_DPDN_MB_XY                              ((0x1546  << 2) + 0xfe320000)
#define MC_OMDN_MB_XY                              ((0x1547  << 2) + 0xfe320000)
#define MC_HCMDBUF_H                               ((0x1548  << 2) + 0xfe320000)
#define MC_HCMDBUF_L                               ((0x1549  << 2) + 0xfe320000)
#define MC_HCMD_H                                  ((0x154a  << 2) + 0xfe320000)
#define MC_HCMD_L                                  ((0x154b  << 2) + 0xfe320000)
#define MC_IDCT_DAT                                ((0x154c  << 2) + 0xfe320000)
#define MC_CTRL_GCLK_CTRL                          ((0x154d  << 2) + 0xfe320000)
#define MC_OTHER_GCLK_CTRL                         ((0x154e  << 2) + 0xfe320000)
//Bit 29:24, mbbot thread ID and token
//Bit 21:16, mc read/write thread ID and token
//Bit 13:8,  mbbot pre-arbiter burst number
//Bit 5:0,   mc pre-arbiter burst number
#define MC_CTRL2                                   ((0x154f  << 2) + 0xfe320000)
// `define DBLK_QUANT            8'h76 // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define ANC1_CANVAS_ADDR      8'h80
//`define ANC2_CANVAS_ADDR      8'h81
//`define REC_CANVAS_ADDR       8'h89
//`define MDEC_PIC_W          8'h8c
//`define MDEC_PIC_H          8'h8d
// mdec_pic_dc_mux_ctrl[31]  -- mcr_hevc_mode
#define MDEC_PIC_DC_MUX_CTRL                       ((0x158d  << 2) + 0xfe320000)
#define MDEC_PIC_DC_CTRL                           ((0x158e  << 2) + 0xfe320000)
#define MDEC_PIC_DC_STATUS                         ((0x158f  << 2) + 0xfe320000)
#define ANC0_CANVAS_ADDR                           ((0x1590  << 2) + 0xfe320000)
#define ANC1_CANVAS_ADDR                           ((0x1591  << 2) + 0xfe320000)
#define ANC2_CANVAS_ADDR                           ((0x1592  << 2) + 0xfe320000)
#define ANC3_CANVAS_ADDR                           ((0x1593  << 2) + 0xfe320000)
#define ANC4_CANVAS_ADDR                           ((0x1594  << 2) + 0xfe320000)
#define ANC5_CANVAS_ADDR                           ((0x1595  << 2) + 0xfe320000)
#define ANC6_CANVAS_ADDR                           ((0x1596  << 2) + 0xfe320000)
#define ANC7_CANVAS_ADDR                           ((0x1597  << 2) + 0xfe320000)
#define ANC8_CANVAS_ADDR                           ((0x1598  << 2) + 0xfe320000)
#define ANC9_CANVAS_ADDR                           ((0x1599  << 2) + 0xfe320000)
#define ANC10_CANVAS_ADDR                          ((0x159a  << 2) + 0xfe320000)
#define ANC11_CANVAS_ADDR                          ((0x159b  << 2) + 0xfe320000)
#define ANC12_CANVAS_ADDR                          ((0x159c  << 2) + 0xfe320000)
#define ANC13_CANVAS_ADDR                          ((0x159d  << 2) + 0xfe320000)
#define ANC14_CANVAS_ADDR                          ((0x159e  << 2) + 0xfe320000)
#define ANC15_CANVAS_ADDR                          ((0x159f  << 2) + 0xfe320000)
#define ANC16_CANVAS_ADDR                          ((0x15a0  << 2) + 0xfe320000)
#define ANC17_CANVAS_ADDR                          ((0x15a1  << 2) + 0xfe320000)
#define ANC18_CANVAS_ADDR                          ((0x15a2  << 2) + 0xfe320000)
#define ANC19_CANVAS_ADDR                          ((0x15a3  << 2) + 0xfe320000)
#define ANC20_CANVAS_ADDR                          ((0x15a4  << 2) + 0xfe320000)
#define ANC21_CANVAS_ADDR                          ((0x15a5  << 2) + 0xfe320000)
#define ANC22_CANVAS_ADDR                          ((0x15a6  << 2) + 0xfe320000)
#define ANC23_CANVAS_ADDR                          ((0x15a7  << 2) + 0xfe320000)
#define ANC24_CANVAS_ADDR                          ((0x15a8  << 2) + 0xfe320000)
#define ANC25_CANVAS_ADDR                          ((0x15a9  << 2) + 0xfe320000)
#define ANC26_CANVAS_ADDR                          ((0x15aa  << 2) + 0xfe320000)
#define ANC27_CANVAS_ADDR                          ((0x15ab  << 2) + 0xfe320000)
#define ANC28_CANVAS_ADDR                          ((0x15ac  << 2) + 0xfe320000)
#define ANC29_CANVAS_ADDR                          ((0x15ad  << 2) + 0xfe320000)
#define ANC30_CANVAS_ADDR                          ((0x15ae  << 2) + 0xfe320000)
#define ANC31_CANVAS_ADDR                          ((0x15af  << 2) + 0xfe320000)
#define DBKR_CANVAS_ADDR                           ((0x15b0  << 2) + 0xfe320000)
#define DBKW_CANVAS_ADDR                           ((0x15b1  << 2) + 0xfe320000)
#define REC_CANVAS_ADDR                            ((0x15b2  << 2) + 0xfe320000)
//28:24, read/write, current canvas idx, used in h264 only now
//23:0, read only, current canvas address, 23:16, Cr canvas addr, 15:8, Cb canvas addr, 7:0, Y  canvas addr
#define CURR_CANVAS_CTRL                           ((0x15b3  << 2) + 0xfe320000)
#define MDEC_PIC_DC_THRESH                         ((0x15b8  << 2) + 0xfe320000)
#define MDEC_PICR_BUF_STATUS                       ((0x15b9  << 2) + 0xfe320000)
#define MDEC_PICW_BUF_STATUS                       ((0x15ba  << 2) + 0xfe320000)
#define MCW_DBLK_WRRSP_CNT                         ((0x15bb  << 2) + 0xfe320000)
#define MC_MBBOT_WRRSP_CNT                         ((0x15bc  << 2) + 0xfe320000)
#define MDEC_PICW_BUF2_STATUS                      ((0x15bd  << 2) + 0xfe320000)
#define WRRSP_FIFO_PICW_DBK                        ((0x15be  << 2) + 0xfe320000)
#define WRRSP_FIFO_PICW_MC                         ((0x15bf  << 2) + 0xfe320000)
#define AV_SCRATCH_0                               ((0x15c0  << 2) + 0xfe320000)
#define AV_SCRATCH_1                               ((0x15c1  << 2) + 0xfe320000)
#define AV_SCRATCH_2                               ((0x15c2  << 2) + 0xfe320000)
#define AV_SCRATCH_3                               ((0x15c3  << 2) + 0xfe320000)
#define AV_SCRATCH_4                               ((0x15c4  << 2) + 0xfe320000)
#define AV_SCRATCH_5                               ((0x15c5  << 2) + 0xfe320000)
#define AV_SCRATCH_6                               ((0x15c6  << 2) + 0xfe320000)
#define AV_SCRATCH_7                               ((0x15c7  << 2) + 0xfe320000)
#define AV_SCRATCH_8                               ((0x15c8  << 2) + 0xfe320000)
#define AV_SCRATCH_9                               ((0x15c9  << 2) + 0xfe320000)
#define AV_SCRATCH_A                               ((0x15ca  << 2) + 0xfe320000)
#define AV_SCRATCH_B                               ((0x15cb  << 2) + 0xfe320000)
#define AV_SCRATCH_C                               ((0x15cc  << 2) + 0xfe320000)
#define AV_SCRATCH_D                               ((0x15cd  << 2) + 0xfe320000)
#define AV_SCRATCH_E                               ((0x15ce  << 2) + 0xfe320000)
#define AV_SCRATCH_F                               ((0x15cf  << 2) + 0xfe320000)
#define AV_SCRATCH_G                               ((0x15d0  << 2) + 0xfe320000)
#define AV_SCRATCH_H                               ((0x15d1  << 2) + 0xfe320000)
#define AV_SCRATCH_I                               ((0x15d2  << 2) + 0xfe320000)
#define AV_SCRATCH_J                               ((0x15d3  << 2) + 0xfe320000)
#define AV_SCRATCH_K                               ((0x15d4  << 2) + 0xfe320000)
#define AV_SCRATCH_L                               ((0x15d5  << 2) + 0xfe320000)
#define AV_SCRATCH_M                               ((0x15d6  << 2) + 0xfe320000)
#define AV_SCRATCH_N                               ((0x15d7  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_co_mb
// bit[21:16] A_id_co_mb
// bit[11:0] wrrsp_count_co_mb
#define WRRSP_CO_MB                                ((0x15d8  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_dcac
// bit[21:16] A_id_dcac
// bit[11:0] wrrsp_count_dcac
#define WRRSP_DCAC                                 ((0x15d9  << 2) + 0xfe320000)
// bit[11:0] wrrsp_count_vld
#define WRRSP_VLD                                  ((0x15da  << 2) + 0xfe320000)
// doublew_cfg0[0];     //       Second Channel Enable, 1:Enable 0:Disable
// doublew_cfg0[3:1];   // [2:0] Endian Control for Luma
// doublew_cfg0[5:4];   // [1:0] Pixel sel by horizontal, 0x:1/2 10:left 11:right
// doublew_cfg0[7:6];   // [1:0] Pixel sel by vertical,   0x:1/2 10:up 11:down
// doublew_cfg0[8];     //       Size by horizontal, 0:original size 1: 1/2 shrunken size
// doublew_cfg0[9];     //       Size by vertical,   0:original size 1: 1/2 shrunken size
// doublew_cfg0[10];    //       1:Round 0:Truncation
// doublew_cfg0[11];    //       DMA Urgent
// doublew_cfg0[17:12]; // [5:0] DMA Burst Number
// doublew_cfg0[23:18]; // [5:0] DMA ID
// doublew_cfg0[26:24]; // [2:0] Endian Control for Chroma
// doublew_cfg0[27];    //       Source from, 1:MCW 0:DBLK
// doublew_cfg0[29:28]; // [1:0] 0x:select both top and bottom 10:select top 11:select bottom
// doublew_cfg0[30];    //       0:no merge 1:automatic merge
// doublew_cfg0[31];    //       0:Y addr no change 1:Y addr divided to half
#define MDEC_DOUBLEW_CFG0                          ((0x15db  << 2) + 0xfe320000)
// doublew_cfg1[7:0];   // [7:0] DMA Canvas Address for Luma
// doublew_cfg1[15:8];  // [7:0] DMA Canvas Address for Chroma
// doublew_cfg1[16];    //       Disable 1st Write -
// doublew_cfg1[17];    //       Reverse to original version -
// doublew_cfg1[18];    //       DMA Address Mode - 0:Canvas Mode 1:Non-Canvas Mode
#define MDEC_DOUBLEW_CFG1                          ((0x15dc  << 2) + 0xfe320000)
// doublew_cfg2[11:0];  //[11:0] vertical flip initial value
// doublew_cfg2[15];    //       vertical flip enable
// doublew_cfg2[24:16]; // [8:0] horizontal flip initial value
// doublew_cfg2[31];    //       horizontal flip enable
#define MDEC_DOUBLEW_CFG2                          ((0x15dd  << 2) + 0xfe320000)
// doublew_cfg3[31:0];  //[31:0] non-canvas start address for Luma -
#define MDEC_DOUBLEW_CFG3                          ((0x15de  << 2) + 0xfe320000)
// doublew_cfg4[31:0];  //[31:0] non-canvas start address for Chroma -
#define MDEC_DOUBLEW_CFG4                          ((0x15df  << 2) + 0xfe320000)
// doublew_cfg5[12:0];  //[12:0] non-canvas picture width for Luma -
// doublew_cfg5[28:16]; //[12:0] non-canvas picture width for Chroma -
#define MDEC_DOUBLEW_CFG5                          ((0x15e0  << 2) + 0xfe320000)
// doublew_cfg6: reserved
#define MDEC_DOUBLEW_CFG6                          ((0x15e1  << 2) + 0xfe320000)
// doublew_cfg7: reserved
#define MDEC_DOUBLEW_CFG7                          ((0x15e2  << 2) + 0xfe320000)
// doublew_status[11:0];//[11:0] wrrsp_count_doublew
// doublew_status[12];  //       doublew_status_busy
// doublew_status[13];  //       doublew_status_error
#define MDEC_DOUBLEW_STATUS                        ((0x15e3  << 2) + 0xfe320000)
#define MDEC_EXTIF_CFG0                            ((0x15e4  << 2) + 0xfe320000)
#define MDEC_EXTIF_CFG1                            ((0x15e5  << 2) + 0xfe320000)
#define MDEC_EXTIF_CFG2                            ((0x15e6  << 2) + 0xfe320000)
#define MDEC_EXTIF_STS0                            ((0x15e7  << 2) + 0xfe320000)
#define MDEC_PICW_BUFDW_CFG0                       ((0x15e8  << 2) + 0xfe320000)
#define MDEC_PICW_BUFDW_CFG1                       ((0x15e9  << 2) + 0xfe320000)
#define MDEC_CAV_LUT_DATAL                         ((0x15ea  << 2) + 0xfe320000)
#define MDEC_CAV_LUT_DATAH                         ((0x15eb  << 2) + 0xfe320000)
#define MDEC_CAV_LUT_ADDR                          ((0x15ec  << 2) + 0xfe320000)
#define MDEC_CAV_CFG0                              ((0x15ed  << 2) + 0xfe320000)
#define MDEC_CRCW                                  ((0x15ee  << 2) + 0xfe320000)
#define MDEC_PIC_DC_CTRL2                          ((0x15ef  << 2) + 0xfe320000)
#define IS_NEW_PIC                                 ((0x15f0  << 2) + 0xfe320000)
#define AXI_ADDR_34                                ((0x15f1  << 2) + 0xfe320000)
//======================================
//  MC Control Register Bits
//
//======================================
// For bits, just copy the defines...don't translate to addresses
    #define MC_ENABLE	    0x0001
    //`define MC_RESET	    16'h0002
    #define SKIP_MB		    0x0004

//======================================
//  MB Info Register Bits
//
//======================================
    #define INTRA_MB	    0x0001

    #define BWD_PRED	    0x0004
    #define FWD_PRED	    0x0008

    #define FLD_MOT		    0x0100
    #define FRM_16x8_MOT	0x0200
    #define DUAL_PRM_MOT	0x0300

    #define FRM_DCT		    0x0000	    // Bit 10
    #define FLD_DCT		    0x0400

//======================================
//  MB Info Register Bits
//
//======================================
    #define I_PIC		    0x0001
    #define P_PIC		    0x0002
    #define B_PIC		    0x0003

    #define FLD_PIC		    0x0000	    // Bit 8
    #define FRM_PIC		    0x0100
//========================================================================
// DBLK Register:  12'h950 - 12'h97f
//========================================================================
#define DBLK_RST                                   ((0x1550  << 2) + 0xfe320000)
#define DBLK_CTRL                                  ((0x1551  << 2) + 0xfe320000)
#define DBLK_MB_WID_HEIGHT                         ((0x1552  << 2) + 0xfe320000)
#define DBLK_STATUS                                ((0x1553  << 2) + 0xfe320000)
#define DBLK_CMD_CTRL                              ((0x1554  << 2) + 0xfe320000)
#define DBLK_MB_XY                                 ((0x1555  << 2) + 0xfe320000)
#define DBLK_QP                                    ((0x1556  << 2) + 0xfe320000)
#define DBLK_Y_BHFILT                              ((0x1557  << 2) + 0xfe320000)
#define DBLK_Y_BHFILT_HIGH                         ((0x1558  << 2) + 0xfe320000)
#define DBLK_Y_BVFILT                              ((0x1559  << 2) + 0xfe320000)
#define DBLK_CB_BFILT                              ((0x155a  << 2) + 0xfe320000)
#define DBLK_CR_BFILT                              ((0x155b  << 2) + 0xfe320000)
#define DBLK_Y_HFILT                               ((0x155c  << 2) + 0xfe320000)
#define DBLK_Y_HFILT_HIGH                          ((0x155d  << 2) + 0xfe320000)
#define DBLK_Y_VFILT                               ((0x155e  << 2) + 0xfe320000)
#define DBLK_CB_FILT                               ((0x155f  << 2) + 0xfe320000)
#define DBLK_CR_FILT                               ((0x1560  << 2) + 0xfe320000)
#define DBLK_BETAX_QP_SEL                          ((0x1561  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL0                            ((0x1562  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL1                            ((0x1563  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL2                            ((0x1564  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL3                            ((0x1565  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL4                            ((0x1566  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL5                            ((0x1567  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL6                            ((0x1568  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL7                            ((0x1569  << 2) + 0xfe320000)
#define DBLK_CLIP_CTRL8                            ((0x156a  << 2) + 0xfe320000)
#define DBLK_STATUS1                               ((0x156b  << 2) + 0xfe320000)
#define DBLK_GCLK_FREE                             ((0x156c  << 2) + 0xfe320000)
#define DBLK_GCLK_OFF                              ((0x156d  << 2) + 0xfe320000)
#define DBLK_AVSFLAGS                              ((0x156e  << 2) + 0xfe320000)
#define DBLK_ERR_HANDLE                            ((0x156f  << 2) + 0xfe320000)
// bit 09:00  -- start mbx
// bit 25:16  -- start mby
// bit 31     -- mb_start
// bit 15:0
#define DBLK_CBPY                                  ((0x1570  << 2) + 0xfe320000)
// bit 11:8 -- deblk_cbpy_bottom
// bit 7:4 -- deblk_cbpy_left
// bit 3:0 -- deblk_cbpy_top
#define DBLK_CBPY_ADJ                              ((0x1571  << 2) + 0xfe320000)
// bit 7:0 -- deblk_cbpc
#define DBLK_CBPC                                  ((0x1572  << 2) + 0xfe320000)
// bit 15 -- bottom_mb
// bit 14 -- left_mb
// bit 13 -- top_mb
// bit 12 -- reserved
// bit 11:8 -- deblk_cbpc_bottom
// bit 7:4 -- deblk_cbpc_left
// bit 3:0 -- deblk_cbpc_top
#define DBLK_CBPC_ADJ                              ((0x1573  << 2) + 0xfe320000)
// bit 15:8 -- deblk_hmvd   -- {left_1, left_0, below_1, below_0, block3-0}
// bit 7:0 -- deblk_vmvd    -- {top_1, top_0, below_1, below_0, block3-0}
#define DBLK_VHMVD                                 ((0x1574  << 2) + 0xfe320000)
// bit 13:12 -- right_vmvd
// bit 11 -- right_above_vmvd
// bit 10 -- left_below_hmvd
// bit 9 -- disable_dblk_luma
// bit 8 -- disable_dblk_chroma
// bit 7 -- bBelowRefDiff
// bit 6 -- bLeftRefDiff
// bit 5 -- bAboveRefDiff
// bit 4 -- reserved
// bit 3 -- s_below
// bit 2 -- s_left
// bit 1 -- s_above
// bit 0 -- s
#define DBLK_STRONG                                ((0x1575  << 2) + 0xfe320000)
// bit 14:10 -- PQUANT
// bit 9:5 -- left_PQUANT
// bit 4:0 -- top_PQUANT
#define DBLK_RV8_QUANT                             ((0x1576  << 2) + 0xfe320000)
#define DBLK_CBUS_HCMD2                            ((0x1577  << 2) + 0xfe320000)
#define DBLK_CBUS_HCMD1                            ((0x1578  << 2) + 0xfe320000)
#define DBLK_CBUS_HCMD0                            ((0x1579  << 2) + 0xfe320000)
#define DBLK_VLD_HCMD2                             ((0x157a  << 2) + 0xfe320000)
#define DBLK_VLD_HCMD1                             ((0x157b  << 2) + 0xfe320000)
#define DBLK_VLD_HCMD0                             ((0x157c  << 2) + 0xfe320000)
#define DBLK_OST_YBASE                             ((0x157d  << 2) + 0xfe320000)
#define DBLK_OST_CBCRDIFF                          ((0x157e  << 2) + 0xfe320000)
//13:8 dblk thread ID and token
//5:0  dblk prearbiter burst num
#define DBLK_CTRL1                                 ((0x157f  << 2) + 0xfe320000)
// MCRCC_CTL1
// 31:3  <reserved[23:0]>
// 2     <cfg_field_pic>
// 1     <sw_rst>
// 0     <bypass_en>
#define MCRCC_CTL1                                 ((0x1580  << 2) + 0xfe320000)
// MCRCC_CTL2
// 31:24    <cfg_cache_anc01_c[7:0]>
// 23:16    <cfg_cache_anc01_y[7:0]>
// 15:8     <cfg_cache_anc00_c[7:0]>
// 7:0      <cfg_cache_anc00_y[7:0]>
#define MCRCC_CTL2                                 ((0x1581  << 2) + 0xfe320000)
// MCRCC_CTL3
// 31:24    <cfg_cache_anc11_c[7:0]>
// 23:16    <cfg_cache_anc11_y[7:0]>
// 15:8     <cfg_cache_anc10_c[7:0]>
// 7:0      <cfg_cache_anc10_y[7:0]>
#define MCRCC_CTL3                                 ((0x1582  << 2) + 0xfe320000)
// bit[31:10] reserved
// bit[9:0] sw_clock_gating control
// [9] vdec clk_en for assist and cbus.
// [8] vdec clk_en for ddr
// [7] vdec clk_en for vcpu
// [6] vdec clk_en for assist
// [5] vdec clk_en for dblk
// [4] vdec clk_en for iqidct
// [3] vdec clk_en for mc
// [2] vdec clk_en for pic_dc
// [1] vdec clk_en for psc
// [0] vdec clk_en for vld
#define GCLK_EN                                    ((0x1583  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  Reset assist, mdec's CBUS
// [3]  Reset mdec's VLD
// [4]  Reset mdec's VLD
// [5]  Reset mdec's VLD
// [6]  Reset mdec's IQIDCT
// [7]  Reset mdec's MC
// [8]  Reset mdec's DBLK
// [9]  Reset mdec's PIC_DC
// [10] Reset mdec's Pscale
// [11] Reset vcpu's MCPU
// [12] Reset vcpu's CCPU
// [13] Reset mmc_pre_arb
#define MDEC_SW_RESET                              ((0x1584  << 2) + 0xfe320000)
// [0]      dblkmerge_bypass
// [2:1]    picture_structure
// [3]      is_mbaff_frame
// [5:4]    canvas_write_mode
// [6]      Reserved
// [7]      write_mask_redge
// [31:6]   Reserved
#define MDEC_DBLKWMERGE_CTRL0                      ((0x1585  << 2) + 0xfe320000)
// [12:0]   dblkwmerge_pic_w
// [15:13]  Reserved
// [28:16]  dblkwmerge_pic_h
// [31:29]  Reserved
#define MDEC_DBLKWMERGE_CTRL1                      ((0x1586  << 2) + 0xfe320000)
//DBLK last address 12'h97f
//
// Closing file:  mdec_regs.h
//
//------------------------------------------------------------------------------
// VLD module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  vld_regs.h
//
//========================================================================
//  VLD module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VLD_CBUS_BASE = 0x16
// -----------------------------------------------
#define VLD_STATUS_CTRL                            ((0x1600  << 2) + 0xfe320000)
//
// bit 15 -- use_separate_c_path
// bit 14 -- reserved
// bit 13 -- h264_co_mb_wr_busy
// bit 12 -- vld_error_protect
// bit 11 -- m4_mv_qpixel
// bit 10 -- use_old_shift_en
// bit 9 -- output_mv_not_pmv
// bit 8:5 -- force_zigzag
// bit 4 -- force_zigzag_en
// bit 3 -- disable_viff_anempty_int
// bit 2 -- disable_m2_ac_coeff_one_cycle
// bit 1 -- forced_reset  force reset pmv
// bit 0 -- mpeg_type  0:mpeg1 1: mpeg2
#define MPEG1_2_REG                                ((0x1601  << 2) + 0xfe320000)
#define F_CODE_REG                                 ((0x1602  << 2) + 0xfe320000)
#define PIC_HEAD_INFO                              ((0x1603  << 2) + 0xfe320000)
#define SLICE_VER_POS_PIC_TYPE                     ((0x1604  << 2) + 0xfe320000)
#define QP_VALUE_REG                               ((0x1605  << 2) + 0xfe320000)
#define MBA_INC                                    ((0x1606  << 2) + 0xfe320000)
#define MB_MOTION_MODE                             ((0x1607  << 2) + 0xfe320000)
//`define PACKET_BYTE_COUNT   8'h08
// bit 15 -- force_search_startcode_en
// bit 14 -- int_cpu_when_error (before do anything)
// bit 13 -- vld_error_reset
// bit 12 -- return_on_slice_header
// bit 6 -- jpeg_ff00_en
// bit 5:0 -- vld_power_ctl
#define POWER_CTL_VLD                              ((0x1608  << 2) + 0xfe320000)
#define MB_WIDTH                                   ((0x1609  << 2) + 0xfe320000)
#define SLICE_QP                                   ((0x160a  << 2) + 0xfe320000)
// `define MB_X_MB_Y           8'h0b   /* current MBX and MBY                  */
#define PRE_START_CODE                             ((0x160b  << 2) + 0xfe320000)
#define SLICE_START_BYTE_01                        ((0x160c  << 2) + 0xfe320000)
#define SLICE_START_BYTE_23                        ((0x160d  << 2) + 0xfe320000)
#define RESYNC_MARKER_LENGTH                       ((0x160e  << 2) + 0xfe320000)
// bit[6:5] - frame/field info, 01 - top, 10 - bottom, 11 - frame
// bit[4:0] - buffer ID
// L0_BUFF_ID_0, L0_BUFF_ID_1, L1_BUFF_ID_0, L1_BUFF_ID_1
#define DECODER_BUFFER_INFO                        ((0x160f  << 2) + 0xfe320000)
#define FST_FOR_MV_X                               ((0x1610  << 2) + 0xfe320000)
#define FST_FOR_MV_Y                               ((0x1611  << 2) + 0xfe320000)
#define SCD_FOR_MV_X                               ((0x1612  << 2) + 0xfe320000)
#define SCD_FOR_MV_Y                               ((0x1613  << 2) + 0xfe320000)
#define FST_BAK_MV_X                               ((0x1614  << 2) + 0xfe320000)
#define FST_BAK_MV_Y                               ((0x1615  << 2) + 0xfe320000)
#define SCD_BAK_MV_X                               ((0x1616  << 2) + 0xfe320000)
#define SCD_BAK_MV_Y                               ((0x1617  << 2) + 0xfe320000)
// Bit 31 -- h264_non_intra_set_IntraType_need (READ Only)
// Bit[30:27] -- Reserved
// Bit 27 -- disable_one_cycle_vld_data_finished_fix
// Bit 26 -- int_wait_non_intra_set_finish
// Bit 25 -- IntraTypeLeft_use_vcw2f
// Bit 24 -- spatial_scale_no_update_when_f_invalid
// Bit 23 -- spatial_scale_no_update_when_f_zero
// Bit 22 -- pure_jpeg_hw_en
// Bit 21 -- auto_read_AC_COEFF
// Bit 20 -- fast_jpeg_hw_en
// Bit 19 -- vld_swap_reset
// Bit 18 -- set_vld_state
// Bit 17:12 -- set_vld_state_data
// Bit 11 -- set_stcode_state
// Bit 10:9 -- set_stcode_state_data
// Bit 8 -- decoder_parameter_reset
// Bit 7:4 -- read_buffer_interlace  0-progressive, 1-interlace, used in VC1
// bit 3 -- disable_new_stcode_search_fix // From GXM
// bit 2 -- weighting_prediction
// bit 1 -- mb_weighting_flag
// bit 0 -- slice_weighting_flag
#define VLD_DECODE_CONTROL                         ((0x1618  << 2) + 0xfe320000)
// bit[15:0] - vld_jpeg_tab_addr
#define VLD_JPEG_TAB_ADDR                          ((0x1619  << 2) + 0xfe320000)
#define VIFF_BIT_CNT                               ((0x161a  << 2) + 0xfe320000)
#define BYTE_ALIGN_PEAK_HI                         ((0x161b  << 2) + 0xfe320000)
#define BYTE_ALIGN_PEAK_LO                         ((0x161c  << 2) + 0xfe320000)
#define NEXT_ALIGN_PEAK                            ((0x161d  << 2) + 0xfe320000)
// bit 31    : byte_aligned_zero_23_from_org // From GXM
// bit 30    : force_shift_out_drop_flag_zero // From GXM
// bit 29    : en_st_protect_from_org // From GXM
// bit 28    : enable_halt_decode_start_voff
// bit 27    : disable_C_pred_check
// bit 26    : disable_I4_pred_check
// bit 25    : disable_I16_pred_check
// bit 24    : check_avs_1st_drop
// bit 23    : enable_cabac_protect // From GXM
// bit 22    : enable_avs_drop_more
// bit 21    : reset_avs_drop_ptr
// bit 20    : reset_cabac_use_next_at_end_req
// bit 19    : vc1_inv_intra_co_mb_ref_rd
// bit 18    : vc1_inv_co_mb_ref_rd
// bit 17    : vc1_inv_intra_co_mb_ref_wr
// bit 16    : vc1_inv_co_mb_ref_wr
// bit 15    : disable_mv_cal_begin_only
// bit 14    : avs_drop_enable
// bit 13:12 : avs_drop_ptr
// bit 11:8  : avs_demu_ctl_reg
// bit 7 : avs_enable
// bit 6 : disable_dblk_hcmd
// bit 5 : disable_mc_hcmd
// bit 4 : first_mode3_set enable
// bit 3 : first_mode3
// bit 2:1 : vc1_profile  0-SP, 1-MP, 2-reserved, 3-AP
// bit 0   : vc1_enable
#define VC1_CONTROL_REG                            ((0x161e  << 2) + 0xfe320000)
#define PMV1_X                                     ((0x1620  << 2) + 0xfe320000)
#define PMV1_Y                                     ((0x1621  << 2) + 0xfe320000)
#define PMV2_X                                     ((0x1622  << 2) + 0xfe320000)
#define PMV2_Y                                     ((0x1623  << 2) + 0xfe320000)
#define PMV3_X                                     ((0x1624  << 2) + 0xfe320000)
#define PMV3_Y                                     ((0x1625  << 2) + 0xfe320000)
#define PMV4_X                                     ((0x1626  << 2) + 0xfe320000)
#define PMV4_Y                                     ((0x1627  << 2) + 0xfe320000)
// Can't use the same address for different defines
// Therefore, create a single define that covers both
// Only appears to be used in micro-code since the VLD hardware is
// hard coded.
// `define M4_TABLE_SELECT     8'h28  // Does this exist in HW ? Added from register_mp2.h
// `define M4_TABLE_OUTPUT     8'h28  // Does this exist in HW ? Added from register_mp2.h
#define M4_TABLE_SELECT                            ((0x1628  << 2) + 0xfe320000)
#define M4_CONTROL_REG                             ((0x1629  << 2) + 0xfe320000)
#define BLOCK_NUM                                  ((0x162a  << 2) + 0xfe320000)
#define PATTERN_CODE                               ((0x162b  << 2) + 0xfe320000)
#define MB_INFO                                    ((0x162c  << 2) + 0xfe320000)
#define VLD_DC_PRED                                ((0x162d  << 2) + 0xfe320000)
#define VLD_ERROR_MASK                             ((0x162e  << 2) + 0xfe320000)
#define VLD_DC_PRED_C                              ((0x162f  << 2) + 0xfe320000)
#define LAST_SLICE_MV_ADDR                         ((0x1630  << 2) + 0xfe320000)
#define LAST_MVX                                   ((0x1631  << 2) + 0xfe320000)
#define LAST_MVY                                   ((0x1632  << 2) + 0xfe320000)
#define VLD_C38                                    ((0x1638  << 2) + 0xfe320000)
#define VLD_C39                                    ((0x1639  << 2) + 0xfe320000)
#define VLD_STATUS                                 ((0x163a  << 2) + 0xfe320000)
#define VLD_SHIFT_STATUS                           ((0x163b  << 2) + 0xfe320000)
// `define VLD_SHIFT_INFO      8'h3b  // Does this exist in HW ? used in $ucode/mpeg4
#define VOFF_STATUS                                ((0x163c  << 2) + 0xfe320000)
#define VLD_C3D                                    ((0x163d  << 2) + 0xfe320000)
#define VLD_DBG_INDEX                              ((0x163e  << 2) + 0xfe320000)
// vld_buff_info -- (index == 0)
// Bit11]    halt_decode_start_voff
// Bit10]    C_pred_error
// Bit[9]    I4_pred_error
// Bit[8]    I16_pred_error
// Bit[7:6]  mv_UR_ready_cnt;
// Bit[5]  vld_wr_idx
// Bit[4]  iq_rd_idx
// Bit[3]  vld_vi_block_rdy_1
// Bit[2]  vld_vi_block_rdy_2
// Bit[1]  voff_empty_1
// Bit[0]  voff_empty_2
// cabac_buff_info_0 -- (index == 1)
// Bit[31] shift_data_ready
// Bit[30:29] Reserved
// Bit[28:24] cabac_buffer_ptr
// Bit[23:0] cabac_buffer
// cabac_buff_info_1 -- (index == 2)
// Bit[31:29] Reserved
// Bit[28:20] Drange
// Bit[19:16] bin_count_4
// Bit[15:13] Reserved
// Bit[12:6] context_mem_do
// Bit[5:3] coeff_state
// Bit[2:0] mvd_state
// h264_mv_present -- (index == 3)
// Bit[31:16] mv_present_l0
// Bit[15:0] mv_present_l1
// h264_mv_cal_info_0 -- (index == 4)
// [31:28] mv_cal_state
// [27:24] direct_spatial_cnt
// Bit[23:21] Reserved
// Bit[20] mv_UR_ready_for_mv_cal
// Bit[19] co_mb_mem_ready_for_mv_cal
// Bit[18] mc_dblk_cmd_if_busy
// Bit[17] h264_co_mb_wr_busy
// Bit[16] H264_cbp_blk_ready
// Bit[15] mc_hcmd_rrdy
// Bit[14] mc_hcmd_srdy
// Bit[13] mc_cmd_if_ready
// Bit[12] mc_hcmd_mv_available
// Bit[11:8] mc_cmd_if_state
// Bit[7] dblk_hcmd_rrdy
// Bit[6] dblk_hcmd_srdy
// Bit[5] dblk_cmd_if_ready
// Bit[4] dblk_hcmd_mv_available
// Bit[3:0] dblk_cmd_if_state
// h264_mv_cal_info_1 -- (index == 5)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l0
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l0
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l0
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l0
// h264_mv_cal_info_2 -- (index == 6)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l1
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l1
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l1
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l1
// h264_co_mb_info -- (index == 7)
// Bit[31:26] Reserved
// Bit[25] mv_scale_cal_busy
// Bit[24:20] co_mv_count
// Bit[19:16] co_mv_process_state
// Bit[15] h264_co_mb_rd_busy
// Bit[15] h264_co_mb_rd_ready
// Bit[13:12] co_mv_transfer_block_cnt
// Bit[11:8] co_mv_transfer_ptr
// Bit[7] co_mv_POC_l1_busy
// Bit[6] h264_weight_scale_cal_en
// Bit[5] weight_cal_busy
// Bit[4] weight_cal_not_finished
// Bit[3:0] weight_process_state
#define VLD_DBG_DATA                               ((0x163f  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO DDR Interface
// --------------------------------------------
// The VIFIFO start pointer into DDR memory is a 32-bit number
// The Start pointer will automatically be truncated to land on
// an 8-byte boundary.  That is, bits [2:0] = 0;
#define VLD_MEM_VIFIFO_START_PTR                   ((0x1640  << 2) + 0xfe320000)
// The current pointer points so some location between the START and END
// pointers.  The current pointer is a BYTE pointer.  That is, you can
// point to any BYTE address within the START/END range
#define VLD_MEM_VIFIFO_CURR_PTR                    ((0x1641  << 2) + 0xfe320000)
#define VLD_MEM_VIFIFO_END_PTR                     ((0x1642  << 2) + 0xfe320000)
// bit[31]    viff_halt_int_en
// bit[30]    viff_halt_read_enable
// bit[29:26] reserved
// bit[25:16] viff_halt_int_bytes
// bit[15:10] reserved
// bit[9:0]   bytes_available
#define VLD_MEM_VIFIFO_BYTES_AVAIL                 ((0x1643  << 2) + 0xfe320000)
// VIFIFO FIFO Control
// bit  [31:24] viff_empty_int_enable_cpu[7:0]
// bit  [23:16] viff_empty_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER < 0x400 Bytes
//   -bit 22 Video BUFFER < 0x200 Bytes
//   -bit 21 Video BUFFER < 0x100 Bytes
//   -bit 20 Video BUFFER < 0x80 Bytes
//   -bit 19 Video BUFFER < 0x40 Bytes
//   -bit 18 Video BUFFER < 0x20 Bytes
//   -bit 17 vififo  < 16 double words
//   -bit 16 vififo  < 8 double words
// bit  [15:13] unused
// bit  [12]    A_urgent
// bit  [11]    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request
// bit  [10]    use_level       Set this bit to 1 to enable filling of the FIFO controlled by the buffer
//                              level control.  If this bit is 0, then use bit[1] to control the enabling of filling
// bit  [9]     Data Ready.     This bit is set when data can be popped
// bit  [8]     fill busy       This bit will be high when we're fetching data from the DDR memory
//                              To reset this module, set cntl_enable = 0, and then wait for busy = 0.
//                              After that you can pulse cntl_init to start over
// bit  [7]     init_with_cntl_init
// bit  [6]     reserved
// bits [5:3]   endian:         see $lib/rtl/ddr_endian.v
// bit  [2]     cntl_empty_en   Set to 1 to enable reading the DDR memory FIFO
//                              Set cntl_empty_en = cntl_fill_en = 0 when pulsing cntl_init
// bit  [1]     cntl_fill_en    Set to 1 to enable reading data from DDR memory
// bit  [0]     cntl_init:      After setting the read pointers, sizes, channel masks
//                              and read masks, set this bit to 1 and then to 0
//                              NOTE:  You don't need to pulse cntl_init if only the start address is
//                              being changed
#define VLD_MEM_VIFIFO_CONTROL                     ((0x1644  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO Buffer Level Manager
// --------------------------------------------
#define VLD_MEM_VIFIFO_WP                          ((0x1645  << 2) + 0xfe320000)
#define VLD_MEM_VIFIFO_RP                          ((0x1646  << 2) + 0xfe320000)
#define VLD_MEM_VIFIFO_LEVEL                       ((0x1647  << 2) + 0xfe320000)
//
// bit  [8]     use_parser_video2_wp
// bit  [7]     vbuf2_out_manual
// bit  [6]     vbuf_out_manual
// bit  [5]     empty (ReadOnly)
// bit  [4]     full (ReadOnly)
// bit  [3:2]   reserved
// bit  [1]     manual mode     Set to 1 for manual write pointer mode
// bit  [0]     Init            Set high then low after everything has been initialized
#define VLD_MEM_VIFIFO_BUF_CNTL                    ((0x1648  << 2) + 0xfe320000)
// bit 31:16 -- drop_bytes
// bit 15:14 -- drop_status (Read-Only)
// bit 13:12 -- sync_match_position (Read-Only)
// bit 11:6 -- reserved
// bit 5:4 -- TIME_STAMP_NUMBER, 0-32bits, 1-64bits, 2-96bits, 3-128bits
// bit 3 -- stamp_soft_reset
// bit 2 -- TIME_STAMP_length_enable
// bit 1 -- TIME_STAMP_sync64_enable
// bit 0 -- TIME_STAMP_enable
#define VLD_TIME_STAMP_CNTL                        ((0x1649  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_0
#define VLD_TIME_STAMP_SYNC_0                      ((0x164a  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_1
#define VLD_TIME_STAMP_SYNC_1                      ((0x164b  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_0
#define VLD_TIME_STAMP_0                           ((0x164c  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_1
#define VLD_TIME_STAMP_1                           ((0x164d  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_2
#define VLD_TIME_STAMP_2                           ((0x164e  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_3
#define VLD_TIME_STAMP_3                           ((0x164f  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_LENGTH
#define VLD_TIME_STAMP_LENGTH                      ((0x1650  << 2) + 0xfe320000)
// bit 15:0 vififo_rd_count
#define VLD_MEM_VIFIFO_WRAP_COUNT                  ((0x1651  << 2) + 0xfe320000)
// bit 29:24 A_brst_num
// bit 21:16 A_id
// bit 15:0 level_hold
#define VLD_MEM_VIFIFO_MEM_CTL                     ((0x1652  << 2) + 0xfe320000)
#define VLD_MEM_VBUF_RD_PTR                        ((0x1653  << 2) + 0xfe320000)
#define VLD_MEM_VBUF2_RD_PTR                       ((0x1654  << 2) + 0xfe320000)
#define VLD_MEM_SWAP_ADDR                          ((0x1655  << 2) + 0xfe320000)
// bit[23:16] - swap_d_count (Read Only)
// bit[15:8]  - swap_a_count (Read Only)
// bit [7] - swap busy (Read Only)
// bit [6:2] - reserved
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - swap active
#define VLD_MEM_SWAP_CTL                           ((0x1656  << 2) + 0xfe320000)
// bit[12]  -- zero_use_cbp_blk
// bit[11]  -- mv_use_abs (only calculate abs)
// bit[10]  -- mv_use_simple_mode (every size count has same weight)
// bit[9]   -- use_simple_mode (every size count has same weight)
// bit[8]   -- reseet_all_count // write only
// bit[7:5] Reserved
// bit[4:0] pic_quality_rd_idx
#define VDEC_PIC_QUALITY_CTRL                      ((0x1657  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- blk88_y_count // 4k will use 20 bits
//   1  -- qp_y_sum // 4k use 27 bits
//   2  -- intra_y_oount // 4k use 20 bits
//   3  -- skipped_y_count // 4k use 20 bits
//   4  -- coeff_non_zero_y_count // 4k use 20 bits
//   5  -- blk66_c_count // 4k will use 20 bits
//   6  -- qp_c_sum // 4k use 26 bits
//   7  -- intra_c_oount // 4k use 20 bits
//   8  -- skipped_cu_c_count // 4k use 20 bits
//   9  -- coeff_non_zero_c_count // 4k use 20 bits
//  10  -- { 1'h0, qp_c_max[6:0], 1'h0, qp_c_min[6:0], 1'h0, qp_y_max[6:0], 1'h0, qp_y_min[6:0]}
//  11  -- blk22_mv_count
//  12  -- {mvy_L1_count[39:32], mvx_L1_count[39:32], mvy_L0_count[39:32], mvx_L0_count[39:32]}
//  13  -- mvx_L0_count[31:0]
//  14  -- mvy_L0_count[31:0]
//  15  -- mvx_L1_count[31:0]
//  16  -- mvy_L1_count[31:0]
//  17  -- {mvx_L0_max, mvx_L0_min} // format : {sign, abs[14:0]}
//  18  -- {mvy_L0_max, mvy_L0_min}
//  19  -- {mvx_L1_max, mvx_L1_min}
//  20  -- {mvy_L1_max, mvy_L1_min}
#define VDEC_PIC_QUALITY_DATA                      ((0x1658  << 2) + 0xfe320000)
// 31:0 vdec_stream_crc
#define VDEC_STREAM_CRC                            ((0x1659  << 2) + 0xfe320000)
// 31:0  h264_buff_start_addr
#define VDEC_H264_TOP_BUFF_START                   ((0x165a  << 2) + 0xfe320000)
// 31:24 top_read_hole ( *16 bytes)
// 23    h264_top_urgent
// 22    read_has_priority
// 21    read_wait_wrrsp (For tiny frame size)
// 20:18 reserved
// 17    h264_top_mode    // 0:16bytes, 1:32bytes
// 16    h264_hw_top_enable
// 15:0  h264_buff_size
#define VDEC_H264_TOP_CFG                          ((0x165b  << 2) + 0xfe320000)
// 31:16 h264_top_rd_offset
// 15:0  h264_top_wr_offset
#define VDEC_H264_TOP_OFFSET                       ((0x165c  << 2) + 0xfe320000)
// 31:24 h264_top_wrrsp
// 23:16 top_pop_mb_count
// 15:7  reserved
// 6     h264_top_load_pending_2   (ReadOnly)
// 5     h264_top_load_pending_1   (ReadOnly)
// 4     h264_top_store_pending   (ReadOnly)
// 3     need_write   (ReadOnly)
// 2     need_read    (ReadOnly)
// 1     A_write      (ReadOnly)
// 0     A_req (busy) (ReadOnly)
#define VDEC_H264_TOP_CTRL                         ((0x165d  << 2) + 0xfe320000)
// crc check
#define VDEC_VLD_CRC_CTL                           ((0x1660  << 2) + 0xfe320000)
#define VDEC_VLD_CRC_SEED                          ((0x1661  << 2) + 0xfe320000)
#define VDEC_VLD_CRC                               ((0x1662  << 2) + 0xfe320000)
//
// Closing file:  vld_regs.h
//
//------------------------------------------------------------------------------
// IQ/IDCT module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  iqidct_regs.h
//
//========================================================================
//  IQ/IDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_IQIDCT_CBUS_BASE = 0x17
// -----------------------------------------------
#define VCOP_CTRL_REG                              ((0x1700  << 2) + 0xfe320000)
#define QP_CTRL_REG                                ((0x1701  << 2) + 0xfe320000)
#define INTRA_QUANT_MATRIX                         ((0x1702  << 2) + 0xfe320000)
#define NON_I_QUANT_MATRIX                         ((0x1703  << 2) + 0xfe320000)
#define DC_SCALER                                  ((0x1704  << 2) + 0xfe320000)
#define DC_AC_CTRL                                 ((0x1705  << 2) + 0xfe320000)
// `define RV_AI_CTRL          8'h05  // ONLY for $ucode/real/amrisc/rv.s reg value from apollo
#define DC_AC_SCALE_MUL                            ((0x1706  << 2) + 0xfe320000)
#define DC_AC_SCALE_DIV                            ((0x1707  << 2) + 0xfe320000)
// `define DC_AC_SCALE_RESULT  8'h06
// `define RESERVED_E07        8'h07
#define POWER_CTL_IQIDCT                           ((0x1708  << 2) + 0xfe320000)
#define RV_AI_Y_X                                  ((0x1709  << 2) + 0xfe320000)
#define RV_AI_U_X                                  ((0x170a  << 2) + 0xfe320000)
#define RV_AI_V_X                                  ((0x170b  << 2) + 0xfe320000)
// bit 15:0 will count up when rv_ai_mb finished when non zero
// and rv_ai_mb_finished_int will be generate when this is not zero
#define RV_AI_MB_COUNT                             ((0x170c  << 2) + 0xfe320000)
// For H264 I in PB picture Use -- dma type : h264_next_intra_dma
#define NEXT_INTRA_DMA_ADDRESS                     ((0x170d  << 2) + 0xfe320000)
// Bit 18 -- neighbor_intra_dcac_do_not_use_reg
// Bit 17 -- neighbor_intra_idct_use_reg
// Bit 16 -- dcac_dma_read_cache_disable
// Bit 15 -- dcac_dma_urgent
// Bit 14 -- nv21_swap
// Bit 13 -- nv21_top_dma
// Bit 12 -- reset_rv_ai_wait_rd_data
// Bit 11 -- set_rv_ai_wait_rd_data [12:11] = 3 means only dec 1 (For Skipped MB of MBAFF)
// Bit 10 -- rv_ai_wait_rd_data (Read Only)
// Bit 9 -- enable_rv_ai_wait_rd_data
// Bit 8 -- disable_vc1_mv_update
// Bit 7 -- pred_dc_signed
// Bit 6 -- inc_vld_ready_count
// Bit 5 -- dec_vld_ready_count
// Bit 4 -- disable_ref_bidir_fix
// Bit 3 -- disable_MV_UL_l1_bot_fix
// Bit 2 -- disable_mb_aff_fix
// Bit 1 -- canvas_addr_7
// Bit 0 -- constrained_intra_pred_flag for H264
#define IQIDCT_CONTROL                             ((0x170e  << 2) + 0xfe320000)
// Bit[31:19] Reserved
// Bit[18] iq_waiting
// Bit[17] iq_om_wr_idx
// Bit[16] iq_om_rd_idx
// Bit[15] iq_om_busy
// Bit[14] iq_om_2_busy
// Bit[13] idx_fifo_0
// Bit[12] idx_fifo_1
// Bit[11] idx_fifo_2
// Bit[10] idx_fifo_3
// Bit[9] idx_fifo_4
// Bit[8] idx_fifo_5
// Bit[7] idx_fifo_6
// Bit[6] idx_fifo_7
// Bit[5:3] idx_fifo_wp
// Bit[2:0] idx_fifo_rp
#define IQIDCT_DEBUG_INFO_0                        ((0x170f  << 2) + 0xfe320000)
// For RTL Simulation Only
#define DEBLK_CMD                                  ((0x1710  << 2) + 0xfe320000)
// Bit[15+16] ds_mc_valid_2
// Bit[14+16] new_idct1_rd_idx_2
// Bit[13+16] new_idct1_wr_idx_2
// Bit[12+16] idct1_buff0_busy_2
// Bit[11+16] idct1_buff1_busy_2
// Bit[10+16] new_idct1_busy_2
// Bit[9+16] iq_om_8val_2
// Bit[8+16] idct1_pipe_busy_2
// Bit[7+16] wait_mb_left_finish_hold_2
// Bit[6+16] new_idct2_rd_idx_2
// Bit[5+16] new_idct2_wr_idx_2
// Bit[4+16] idct2_buff0_busy_2
// Bit[3+16] idct2_buff1_busy_2
// Bit[2+16] idct2_en_2
// Bit[1+16] new_idct2_busy_2
// Bit[0+16] new_idct1_ready_2
// Bit[15] ds_mc_valid_1
// Bit[14] new_idct1_rd_idx_1
// Bit[13] new_idct1_wr_idx_1
// Bit[12] idct1_buff0_busy_1
// Bit[11] idct1_buff1_busy_1
// Bit[10] new_idct1_busy_1
// Bit[9] iq_om_8val_1
// Bit[8] idct1_pipe_busy_1
// Bit[7] wait_mb_left_finish_hold_1
// Bit[6] new_idct2_rd_idx_1
// Bit[5] new_idct2_wr_idx_1
// Bit[4] idct2_buff0_busy_1
// Bit[3] idct2_buff1_busy_1
// Bit[2] idct2_en_1
// Bit[1] new_idct2_busy_1
// Bit[0] new_idct1_ready_1
#define IQIDCT_DEBUG_IDCT                          ((0x1711  << 2) + 0xfe320000)
// bit 31 -- convas_enable
// bit 30:24 -- convas_x_count ( 8 pixels / 64 bits )
// bit 23:16 -- convas_y_count
// bit 17 -- I_in_P_prefetch_active
// bit 16 -- force_byte64_bypass
// bit 15   -- dcac_dma_busy
// bit 14   -- dcac_dma_read_cache_active
// bit 13:8 -- dcac_dma_count
// bit 7    -- dcac_dma_rw
// bit 6    -- dcac_skip_read_mode
// bit 5:0  -- dcac_dma_offset
#define DCAC_DMA_CTRL                              ((0x1712  << 2) + 0xfe320000)
// when (convas_enable == 0 )
//   bit 31:0 dcac_dma_addr
// when (convas_enable == 1 )
//   bit 31:25 canvas_addr (7 bits)
//   bit 24:12 convas_y_start ( 13 btis )
//   bit 11:0  convas_x_start ( 12 btis )
#define DCAC_DMA_ADDRESS                           ((0x1713  << 2) + 0xfe320000)
// bit 7:0 -- dcac_cpu_addr
#define DCAC_CPU_ADDRESS                           ((0x1714  << 2) + 0xfe320000)
// bit 31:0 -- dcac_cpu_data
#define DCAC_CPU_DATA                              ((0x1715  << 2) + 0xfe320000)
// bit 31:19 -- reserved
// bit 18:16 -- block_num_reg -- Read-Only
// bit 15:0 -- dcac_mb_count
#define DCAC_MB_COUNT                              ((0x1716  << 2) + 0xfe320000)
// bit 31:19 -- reserved
//   bit 18 -- iq 3fifo bypass en
// For H264 :
//   bit 17:2 -- h264_quant
//   bit 11:6 -- h264_quant_c
//   bit  5:0 -- h264_quant_c
// For VC1 :
//   bit    17 -- qindex_GT_8
//   bit    16 -- HalfQPStep
//   bit 15:12 -- eQuantMode
//   bit 11:6  -- AltPQuant
//   bit  5:0  -- PQuant
//
#define IQ_QUANT                                   ((0x1717  << 2) + 0xfe320000)
// bit 31:24  -- bitplane_width
// bit 23:16  -- bitplane_height
// bit 15:14  -- bitplane_start_x
// bit 13:12  -- bitplane_start_y
// bit 11:4   -- reserved
// bit 3:1    -- bitplane_type
// bit 0      -- bitplane_busy
#define VC1_BITPLANE_CTL                           ((0x1718  << 2) + 0xfe320000)
// bit 24:16  -- wq_param1
// bit  8: 0  -- wq_param0
#define AVSP_IQ_WQ_PARAM_01                        ((0x1719  << 2) + 0xfe320000)
// bit 24:16  -- wq_param3
// bit  8: 0  -- wq_param2
#define AVSP_IQ_WQ_PARAM_23                        ((0x171a  << 2) + 0xfe320000)
// bit 24:16  -- wq_param5
// bit  8: 0  -- wq_param4
#define AVSP_IQ_WQ_PARAM_45                        ((0x171b  << 2) + 0xfe320000)
// bit    31  -- weight_quant_en
// bit 17:16  -- current_scene_model
// bit 12: 8  -- chroma_qp_delta_cr
// bit  4: 0  -- chroma_qp_delta_cb
#define AVSP_IQ_CTL                                ((0x171c  << 2) + 0xfe320000)
// bit 30:28 - rd_buf_wr_addr // Read Only
// bit 27    - Reserved
// bit 26:24 - rd_buf_rd_addr // Read Only
// bit 23:20 - rd_data_pending // Read Only
// bit 19:16 - rd_cache_valid_cnt // Read Only
// bit 15    - Reserved
// bit 14:12 - ddr_byte64_rd_status // READ Only
// bit 11    - Reserved
// bit 10:8  - wr_buf_rd_ptr  // Read Only
// bit  7:4  - wr_buf_cnt     // Read Only
// bit  3:2  - rd_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:invalid_cache
// bit  1:0  - wr_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:flush
#define DCAC_DDR_BYTE64_CTL                        ((0x171d  << 2) + 0xfe320000)
#define DCAC_DMA_MIN_ADDR                          ((0x171e  << 2) + 0xfe320000)
#define DCAC_DMA_MAX_ADDR                          ((0x171f  << 2) + 0xfe320000)
// bit[31:28] - RV_AI_BUFF_INC  // 6 for normal 12 for MBAFF
// bit[27] - dcac_dma_hw_enable
// bit[26] - dcac_dma_int_use_state
// bit[18] - I_in_P_prefetch_active_disable
// bit[17] - force_top_intra_mv_bypass_disable
// bit[16] - dcac_dma_limit_enable
// bit[15:12] - max_wrrsp // 0 small size, otherwise use RV_AI_BUFF_INC
// bit[11:8] - max_wr_buf_rd_ptr // 0
// bit[7:4] - max_wr_buf_cnt // 7
// bit[3] dcac_dma_comp_busy_wrrsp_en
// bit[2] dcac_dma_comp_busy_wr_buf_rd_ptr_en
// bit[1] dcac_dma_comp_busy_wr_buf_cnt_en
// bit[0] dcac_dma_comp_busy_dma_busy_en
#define DCAC_DMA_HW_CTL_CFG                        ((0x1720  << 2) + 0xfe320000)
// bit[31] - inc_pic_mb_count
// bit[30] - dec_pic_mb_count
// bit[15:0] i_pic_mb_count (when not inc_pic_mb_count)
#define I_PIC_MB_COUNT_HW                          ((0x1721  << 2) + 0xfe320000)
// bit[9]   dec_mv_cal_ready  // work_with set_mv_cal_ready together
// bit[8]   mb_aff_added_dma
// bit[7]   set_mv_cal_ready  // need to send H264_SET_CLEAR_MV_CAL_READY
// bit[6]   DCAC_PREVIOUS_mb_type_eq_0
// bit[5:4] ai_dma_buffer
// bit[3:2] need_read_top_info
// bit[1:0] read_top_info_state
#define DCAC_DMA_HW_INFO                           ((0x1722  << 2) + 0xfe320000)
// bit[31:16] ai_read_offset
// bit[15:0]  ai_write_offset
#define DCAC_DMA_HW_OFFSET                         ((0x1723  << 2) + 0xfe320000)
// bit[23:16] mb_width
// bit[15:0] RV_AI_BUFF_START
#define DCAC_DMA_HW_BUFF_START                     ((0x1724  << 2) + 0xfe320000)
// bit[31:0] NEXT_INTRA_READ_ADDR
#define NEXT_INTRA_READ_ADDR_HW                    ((0x1725  << 2) + 0xfe320000)
// bit[31] dcac_dma_comp_busy (Read Only)
// bit[30] ai_read_start_update_enable (Write Only) wr_buf_cnt_busy(Read)
// bit[29] ai_write_start_update_enable(Write Only) wr_buf_rd_ptr_busy(Read)
// bit[28] rv_ai_status_update_enable (Write Only) wrrsp_busy(Read)
// bit[27:16] ai_read_start
// bit[15:4]  ai_write_start
// bit[3:0]   rv_ai_status
#define DCAC_DMA_HW_CTL                            ((0x1726  << 2) + 0xfe320000)
// bit[31:0] mbbot_addr
#define DCAC_DMA_HW_MBBOT_ADDR                     ((0x1727  << 2) + 0xfe320000)
// bit[31:16] total_mby
// bit[15:0] DCAC_MBX
#define DCAC_DMA_HW_MBXY                           ((0x1728  << 2) + 0xfe320000)
// bit[27:16] - MBX
// bit[15:0]  - slice_mb_count
#define SET_HW_TLR                                 ((0x1729  << 2) + 0xfe320000)
// crc check
#define VDEC_IQIDCT_CRC_CTL                        ((0x172a  << 2) + 0xfe320000)
#define VDEC_IQIDCT_CRC_SEED                       ((0x172b  << 2) + 0xfe320000)
#define VDEC_IQIDCT_CRC                            ((0x172c  << 2) + 0xfe320000)
    #define RAM_TEST_CMD        0x002
    #define RAM_TEST_ADDR       0x003
    #define RAM_TEST_DATAH      0x004
    #define RAM_TEST_DATAL      0x005

    #define RAM_TEST_RD_CMD	    0x0000
    #define RAM_TEST_WR_CMD	    0x8000
    #define IDCT_TM2_PT0	    0x0001
    #define IDCT_TM2_PT1	    0x0002
    #define IDCT_TM1_PT0	    0x0004
    #define IDCT_TM1_PT1	    0x0008
    #define IQ_OMEM_PT0	        0x0010
    #define IQ_OMEM_PT1	        0x0020
    #define MC_IMEM_PT0	        0x0040
    #define ALL_RAM_PTS	        0x007f
//======================================
//  VCOP Control Register Bits
//
//======================================
    //`define IQIDCT_RESET	    16'h0001	    // Bit 0
    #define QM_WEN		    0x0002	    // Bit 1
    #define IQIDCT_ENABLE	    0x0004	    // Bit 2
    #define INTRA_QM	    0x0008	    // Bit 3	0 = Use default; 1 = use loaded
    #define NINTRA_QM	    0x0010	    // Bit 4	0 = Use default; 1 = use loaded
//======================================
//  QP Control Register Bits
//
//======================================
    #define INTRA_MODE	    0x0080	    // Bit 7
// Duplicate Address:  When actually used
// please move to a different address
// `define FLD_DCT_TYPE	    16'h0100	    // Bit 8	0 = Frame DCT; 1 = field DCT
//
// Closing file:  iqidct_regs.h
//
//------------------------------------------------------------------------------
// VCPU module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  vcpu_regs.h
//
//========================================================================
//  VCPU module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VCPU_CBUS_BASE = 0x13
// -----------------------------------------------
#define MSP                                        ((0x1300  << 2) + 0xfe320000)
#define MPSR                                       ((0x1301  << 2) + 0xfe320000)
#define MINT_VEC_BASE                              ((0x1302  << 2) + 0xfe320000)
#define MCPU_INTR_GRP                              ((0x1303  << 2) + 0xfe320000)
#define MCPU_INTR_MSK                              ((0x1304  << 2) + 0xfe320000)
#define MCPU_INTR_REQ                              ((0x1305  << 2) + 0xfe320000)
#define MPC_P                                      ((0x1306  << 2) + 0xfe320000)
#define MPC_D                                      ((0x1307  << 2) + 0xfe320000)
#define MPC_E                                      ((0x1308  << 2) + 0xfe320000)
#define MPC_W                                      ((0x1309  << 2) + 0xfe320000)
#define MINDEX0_REG                                ((0x130a  << 2) + 0xfe320000)
#define MINDEX1_REG                                ((0x130b  << 2) + 0xfe320000)
#define MINDEX2_REG                                ((0x130c  << 2) + 0xfe320000)
#define MINDEX3_REG                                ((0x130d  << 2) + 0xfe320000)
#define MINDEX4_REG                                ((0x130e  << 2) + 0xfe320000)
#define MINDEX5_REG                                ((0x130f  << 2) + 0xfe320000)
#define MINDEX6_REG                                ((0x1310  << 2) + 0xfe320000)
#define MINDEX7_REG                                ((0x1311  << 2) + 0xfe320000)
#define MMIN_REG                                   ((0x1312  << 2) + 0xfe320000)
#define MMAX_REG                                   ((0x1313  << 2) + 0xfe320000)
#define MBREAK0_REG                                ((0x1314  << 2) + 0xfe320000)
#define MBREAK1_REG                                ((0x1315  << 2) + 0xfe320000)
#define MBREAK2_REG                                ((0x1316  << 2) + 0xfe320000)
#define MBREAK3_REG                                ((0x1317  << 2) + 0xfe320000)
#define MBREAK_TYPE                                ((0x1318  << 2) + 0xfe320000)
#define MBREAK_CTRL                                ((0x1319  << 2) + 0xfe320000)
#define MBREAK_STAUTS                              ((0x131a  << 2) + 0xfe320000)
#define MDB_ADDR_REG                               ((0x131b  << 2) + 0xfe320000)
#define MDB_DATA_REG                               ((0x131c  << 2) + 0xfe320000)
#define MDB_CTRL                                   ((0x131d  << 2) + 0xfe320000)
#define MSFTINT0                                   ((0x131e  << 2) + 0xfe320000)
#define MSFTINT1                                   ((0x131f  << 2) + 0xfe320000)
#define CSP                                        ((0x1320  << 2) + 0xfe320000)
#define CPSR                                       ((0x1321  << 2) + 0xfe320000)
#define CINT_VEC_BASE                              ((0x1322  << 2) + 0xfe320000)
#define CCPU_INTR_GRP                              ((0x1323  << 2) + 0xfe320000)
#define CCPU_INTR_MSK                              ((0x1324  << 2) + 0xfe320000)
#define CCPU_INTR_REQ                              ((0x1325  << 2) + 0xfe320000)
#define CPC_P                                      ((0x1326  << 2) + 0xfe320000)
#define CPC_D                                      ((0x1327  << 2) + 0xfe320000)
#define CPC_E                                      ((0x1328  << 2) + 0xfe320000)
#define CPC_W                                      ((0x1329  << 2) + 0xfe320000)
#define CINDEX0_REG                                ((0x132a  << 2) + 0xfe320000)
#define CINDEX1_REG                                ((0x132b  << 2) + 0xfe320000)
#define CINDEX2_REG                                ((0x132c  << 2) + 0xfe320000)
#define CINDEX3_REG                                ((0x132d  << 2) + 0xfe320000)
#define CINDEX4_REG                                ((0x132e  << 2) + 0xfe320000)
#define CINDEX5_REG                                ((0x132f  << 2) + 0xfe320000)
#define CINDEX6_REG                                ((0x1330  << 2) + 0xfe320000)
#define CINDEX7_REG                                ((0x1331  << 2) + 0xfe320000)
#define CMIN_REG                                   ((0x1332  << 2) + 0xfe320000)
#define CMAX_REG                                   ((0x1333  << 2) + 0xfe320000)
#define CBREAK0_REG                                ((0x1334  << 2) + 0xfe320000)
#define CBREAK1_REG                                ((0x1335  << 2) + 0xfe320000)
#define CBREAK2_REG                                ((0x1336  << 2) + 0xfe320000)
#define CBREAK3_REG                                ((0x1337  << 2) + 0xfe320000)
#define CBREAK_TYPE                                ((0x1338  << 2) + 0xfe320000)
#define CBREAK_CTRL                                ((0x1339  << 2) + 0xfe320000)
#define CBREAK_STAUTS                              ((0x133a  << 2) + 0xfe320000)
#define CDB_ADDR_REG                               ((0x133b  << 2) + 0xfe320000)
#define CDB_DATA_REG                               ((0x133c  << 2) + 0xfe320000)
#define CDB_CTRL                                   ((0x133d  << 2) + 0xfe320000)
#define CSFTINT0                                   ((0x133e  << 2) + 0xfe320000)
#define CSFTINT1                                   ((0x133f  << 2) + 0xfe320000)
#define IMEM_DMA_CTRL                              ((0x1340  << 2) + 0xfe320000)
#define IMEM_DMA_ADR                               ((0x1341  << 2) + 0xfe320000)
#define IMEM_DMA_COUNT                             ((0x1342  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_imem
// bit[21:16] A_id_imem
// bit[11:0] wrrsp_count_imem (reserved)
#define WRRSP_IMEM                                 ((0x1343  << 2) + 0xfe320000)
#define LMEM_DMA_CTRL                              ((0x1350  << 2) + 0xfe320000)
#define LMEM_DMA_ADR                               ((0x1351  << 2) + 0xfe320000)
#define LMEM_DMA_COUNT                             ((0x1352  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_lmem
// bit[21:16] A_id_lmem
// bit[11:0] wrrsp_count_lmem
#define WRRSP_LMEM                                 ((0x1353  << 2) + 0xfe320000)
#define MAC_CTRL1                                  ((0x1360  << 2) + 0xfe320000)
#define ACC0REG1                                   ((0x1361  << 2) + 0xfe320000)
#define ACC1REG1                                   ((0x1362  << 2) + 0xfe320000)
#define MAC_CTRL2                                  ((0x1370  << 2) + 0xfe320000)
#define ACC0REG2                                   ((0x1371  << 2) + 0xfe320000)
#define ACC1REG2                                   ((0x1372  << 2) + 0xfe320000)
#define CPU_TRACE                                  ((0x1380  << 2) + 0xfe320000)
//
// Closing file:  vcpu_regs.h
//
//------------------------------------------------------------------------------
// HENC module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  henc_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_HENC_CBUS_BASE = 0x0a
// -----------------------------------------------
#define HENC_SCRATCH_0                             ((0x1ac0  << 2) + 0xfe320000)
#define HENC_SCRATCH_1                             ((0x1ac1  << 2) + 0xfe320000)
#define HENC_SCRATCH_2                             ((0x1ac2  << 2) + 0xfe320000)
#define HENC_SCRATCH_3                             ((0x1ac3  << 2) + 0xfe320000)
#define HENC_SCRATCH_4                             ((0x1ac4  << 2) + 0xfe320000)
#define HENC_SCRATCH_5                             ((0x1ac5  << 2) + 0xfe320000)
#define HENC_SCRATCH_6                             ((0x1ac6  << 2) + 0xfe320000)
#define HENC_SCRATCH_7                             ((0x1ac7  << 2) + 0xfe320000)
#define HENC_SCRATCH_8                             ((0x1ac8  << 2) + 0xfe320000)
#define HENC_SCRATCH_9                             ((0x1ac9  << 2) + 0xfe320000)
#define HENC_SCRATCH_A                             ((0x1aca  << 2) + 0xfe320000)
#define HENC_SCRATCH_B                             ((0x1acb  << 2) + 0xfe320000)
#define HENC_SCRATCH_C                             ((0x1acc  << 2) + 0xfe320000)
#define HENC_SCRATCH_D                             ((0x1acd  << 2) + 0xfe320000)
#define HENC_SCRATCH_E                             ((0x1ace  << 2) + 0xfe320000)
#define HENC_SCRATCH_F                             ((0x1acf  << 2) + 0xfe320000)
#define HENC_SCRATCH_G                             ((0x1ad0  << 2) + 0xfe320000)
#define HENC_SCRATCH_H                             ((0x1ad1  << 2) + 0xfe320000)
#define HENC_SCRATCH_I                             ((0x1ad2  << 2) + 0xfe320000)
#define HENC_SCRATCH_J                             ((0x1ad3  << 2) + 0xfe320000)
#define HENC_SCRATCH_K                             ((0x1ad4  << 2) + 0xfe320000)
#define HENC_SCRATCH_L                             ((0x1ad5  << 2) + 0xfe320000)
#define HENC_SCRATCH_M                             ((0x1ad6  << 2) + 0xfe320000)
#define HENC_SCRATCH_N                             ((0x1ad7  << 2) + 0xfe320000)
// bit [7:0] data_feed_buff_id
#define IE_DATA_FEED_BUFF_INFO                     ((0x1ad8  << 2) + 0xfe320000)
//
// Closing file:  henc_regs.h
//
//------------------------------------------------------------------------------
// VLC module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  vlc_regs.h
//
//========================================================================
//  VLC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_VLC_CBUS_BASE = 0x0d
// -----------------------------------------------
// Bit[31:28] - henc_status
// Bit[27:9] - reserved
// Bit[8]    disable_UVLC_SKIP_fix
// Bit[7]    mc_hcmd_buff_enable
// Bit[6]    mc_hcmd_use_mc_hcmd_buff
// Bit[5]    mc_hcmd_use_mc_hcmd_hw_start
// Bit[4]    no_mc_out_null_non_skipped_mb
// Bit[3]    mc_out_even_skipped_mb
// Bit[2] - hcmd_enable
// Bit[1] - vlc_control_enable (0 will treat as soft_reset)
// Bit[0] - vlc_input_enable (enable input interface)
#define VLC_STATUS_CTRL                            ((0x1d00  << 2) + 0xfe320000)
// Bit [31]  - small_luma_ignore_chroma
// Bit[30:16] - Reserved
// Bit [15]  - enable_free_clk_mc_hcmd_buff
// Bit [14]  - enable_free_clk_reg
// Bit [13]  - enable_free_clk_stream
// Bit [12]  - enable_free_clk_pre_buff
// Bit [11]  - enable_free_clk_vb_buff
// Bit [10]  - enable_free_clk_dc_input
// Bit [9]   - enable_free_clk_input
// Bit [8]   - enable_free_clk_mv_cal
// Bit [7]   - enable_free_clk_status
// Bit [6]   - enable_free_clk_mc_dblk_cmd_if
// Bit [5]   - disable_mvd_enc_finished
// Bit [4]   - I16MB_share_ipred_mode_with_I4MB
// Bit [3]   - fixed_picture_qp
// Bit [2]   - use_set_b8_mode ( not used now)
// Bit [1]   - use_set_mb_skip_run
// Bit [0]   - pop_coeff_even_all_zero
#define VLC_CONFIG                                 ((0x1d01  << 2) + 0xfe320000)
// --------------------------------------------
// Bitstream DDR Interface
// --------------------------------------------
#define VLC_VB_START_PTR                           ((0x1d10  << 2) + 0xfe320000)
#define VLC_VB_END_PTR                             ((0x1d11  << 2) + 0xfe320000)
#define VLC_VB_WR_PTR                              ((0x1d12  << 2) + 0xfe320000)
// Read Only, VLC_VB_SW_RD_PTR or VLC_VB_HW_RD_PTR
#define VLC_VB_RD_PTR                              ((0x1d13  << 2) + 0xfe320000)
#define VLC_VB_SW_RD_PTR                           ((0x1d14  << 2) + 0xfe320000)
// Read Only
#define VLC_VB_LEFT                                ((0x1d15  << 2) + 0xfe320000)
// VB FIFO Control
// bit  [31:24] vb_full_int_enable_cpu[7:0]
// bit  [23:16] vb_full_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER LEFT < 0x400 Bytes
//   -bit 22 Video BUFFER LEFT < 0x200 Bytes
//   -bit 21 Video BUFFER LEFT < 0x100 Bytes
//   -bit 20 Video BUFFER LEFT < 0x80 Bytes
//   -bit 19 Video BUFFER LEFT < 0x40 Bytes
//   -bit 18 Video BUFFER LEFT < 0x20 Bytes
//   -bit 17 vbfifo left  < 16 double words (8x64bits)
//   -bit 16 vbfifo left  < 8 double words (4x64bits)
// bit  [15]    wr_ptr_int_enable_cpu
// bit  [14]    wr_ptr_int_enable_amrisc
// bit  [13]    wr_ptr_int (Read Only, write 1 will clear)
// bit  [12]    vb_full_int_enable_cpu(Read Only)
// bit  [11]    vb_full_int_enable_amrisc(Read Only)
// bit  [10]    reserved
// bit  [9]     use_vb_hw_rd_ptr
// bit  [8]     vb_always_ready Set to 1 to ignore vb_level blocking DDR write
// bit  [7]     vb_ready_for_transfer (Read Only)
// bit  [6]     data_ready_for_transfer (Read Only)
// bits [5:3]   vb_endian       Set VB Endian inside DDR memory
// bit  [2]     vb_write_busy   Read Only - indicate DDR write busy
// bit  [1]     vb_write_en     Set to 1 to enable writing data to DDR memory
// bit  [0]     vb_soft_reset   Soft reset
#define VLC_VB_CONTROL                             ((0x1d16  << 2) + 0xfe320000)
// bit 31    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request  // default : 0
// bit 30    A_urgent  // default : 0
// bit 29:24 A_brst_num // default : 0x3f
// bit 23:22 reserved
// bit 21:16 A_id  // default : 0x20
// bit 15:0  vb_left_hold // default : 0
#define VLC_VB_MEM_CTL                             ((0x1d17  << 2) + 0xfe320000)
// vb_wr_ptr address to generate interrupt
#define VLC_VB_INT_PTR                             ((0x1d18  << 2) + 0xfe320000)
// bit[31:12] reserved
// bit[11:0] vlc_wrrsp_count
#define VLC_WRRSP                                  ((0x1d19  << 2) + 0xfe320000)
#define VLC_TOTAL_BYTES                            ((0x1d1a  << 2) + 0xfe320000)
// bit  [31:26] reserved
// bit  [25]    vb_flush
// bit  [24]    vb_reg_ready
// bit  [23:16] vb_buff_left     -- Read only
// bit  [15:8]  vb_buff_wr_point -- RW
// bit  [7:0]   vb_buff_rd_point -- RW
#define VLC_VB_BUFF                                ((0x1d1b  << 2) + 0xfe320000)
// bit[31]    flush_vlc_pre_buff
// bit[30:27] reserved
// bit[26:24] vb_pre_buff_level
// bit[23:0]  vb_pre_buff_data[55:32]
#define VLC_VB_PRE_BUFF_HI                         ((0x1d1c  << 2) + 0xfe320000)
// bit[31:0] vb_pre_buff_data[31:0]
#define VLC_VB_PRE_BUFF_LOW                        ((0x1d1d  << 2) + 0xfe320000)
// bit[31]    stream_encap_enable  // 0x0000(00-03) will be changed to 0x000003(00-03) if enabled
// bit[30:29] stream_encap_delay   // delay bytes for encap used
// bit[28:24] stream_buff_point
// bit[23:0]  stream_buff_data
#define VLC_STREAM_BUFF                            ((0x1d1e  << 2) + 0xfe320000)
// bit[31]    push_stream_block - Read Only (Will set if vb_buff full)
// bit[30]    push_stream_busy  - Read Only (busy when output one byte from stream_buf (max 2 clocks for 8 bits push)
// bit[29:28] stream_encap_status - Read Only
// bit[27:21] reserved
// Long Mode : (Amrisc need movilo and mvihi high to set stream_info)
//   bit[20:16] push_stream_long_length (0 or 31 : Mid or Short mode)
//   bit[15:0]  push_stream_data
// Mid Mode : (Amrisc need movi to set stream_info)
//   bit[15:12]] push_stream_mid_length (1-12 : mid mode active, 0-short mode, 15 - byte align)
//   bit[11:0]  push_stream_data
// Short Mode : (Amrisc can use mtspi to push stream directly)
//   bit[7:5] push_stream_short_length (0-5 : short length, else - invalid)
//   bit[4:0]  push_stream_data
#define VLC_PUSH_STREAM                            ((0x1d1f  << 2) + 0xfe320000)
// bit[15:8] ELEMENT_LENGTH
// bit[7:1]  reserved
// bit[0]  Write - push start, Read - Push Busy
#define VLC_PUSH_ELEMENT                           ((0x1d20  << 2) + 0xfe320000)
#define VLC_ELEMENT_DATA                           ((0x1d21  << 2) + 0xfe320000)
// bit[9] reset_last_dquant_ne_zero
// bit[8] set_last_dquant_ne_zero
// bit[7] hcmd_intra_use_sw_info
// bit[6] hcmd_use_sw_info
// bit[5] always_use_info_0_cbp_blk
// bit[4] always_update_info_0_cbp_blk
// bit[3] reset_left_mb_wr
// bit[2] reset_top_mb_wr
// bit[1] set_left_mb_wr
// bit[0] set_top_mb_wr
#define VLC_SPECIAL_CTL                            ((0x1d22  << 2) + 0xfe320000)
// bit[28]    left_intra
// bit[27:22] left_quant
// bit[21:16] left_quant_c
// bit[12]    top_intra
// bit[11:6]  top_quant
// bit[5:0]   top_quant_c
#define VLC_HCMD_T_L_INFO                          ((0x1d23  << 2) + 0xfe320000)
// bit[12]    cur_intra
// bit[11:6]  cur_quant
// bit[5:0]   cur_quant_c
#define VLC_HCMD_CUR_INFO                          ((0x1d24  << 2) + 0xfe320000)
// bit[13]    top_left_info_in_data_mv_cal
// bit[12]    only_use_info_0_top_left_in_I
// bit[11]    top_left_info_in_data
// bit[10]    early_mix_mc_hcmd
// bit[9]     update_top_left_mix
// bit[8]     p_top_left_mix
// bit[7]     mv_cal_mixed_type
// bit[6]     mc_hcmd_mixed_type
// bit[5]     use_separate_int_control
// bit[4]     hcmd_intra_use_q_info
// bit[3]     hcmd_left_use_prev_info
// bit[2]     hcmd_use_q_info
// bit[1]     use_q_delta_quant
// bit[0]     detect_I16_from_I4
#define VLC_ADV_CONFIG                             ((0x1d25  << 2) + 0xfe320000)
//   31 - use_hcmd_mb_xy_auto
//23:16 - hcmd_max_mb_x
//15:8  - hcmd_mb_y_auto
// 7:0  - hcmd_mb_x_auto
#define VLC_HCMD_MBXY_AUTO                         ((0x1d26  << 2) + 0xfe320000)
// bit[31:0] vlc_int_control_inter -- will be used when use_separate_int_control is set
#define VLC_INT_CONTROL_INTER                      ((0x1d2f  << 2) + 0xfe320000)
// --------------------------------------------
// Picture VLC
// --------------------------------------------
// (&(int|(~AND_enable))|(|(int&OR_enable)))
// bit[31]    OR interrupt Enable Reserved
// bit[30]    OR interrupt Enable for mv_busy
// bit[29]    OR interrupt Enable for b8_mode_busy
// bit[28]    OR interrupt Enable for mb_skip_run_busy
// bit[27]    OR interrupt Enable for cbp_busy
// bit[26]    OR interrupt Enable for Reserved
// bit[25]    OR interrupt Enable for Reserved
// bit[24]    OR interrupt Enable for mb_info_busy
// bit[23]    AND interrupt Enable Reserved
// bit[22]    AND interrupt Enable for mv_busy
// bit[21]    AND interrupt Enable for b8_mode_busy
// bit[20]    AND interrupt Enable for mb_skip_run_busy
// bit[19]    AND interrupt Enable for cbp_busy
// bit[18]    AND interrupt Enable for Reserved
// bit[17]    AND interrupt Enable for Reserved
// bit[16]    AND interrupt Enable for mb_info_busy
// bit[15]    OR interrupt Enable Reserved
// bit[14]    OR interrupt Enable for mvd
// bit[13]    OR interrupt Enable for b8_mode
// bit[12]    OR interrupt Enable for mb_skip_run
// bit[11]    OR interrupt Enable for cbp_ready
// bit[10]    OR interrupt Enable for c_ipred_mode_ready
// bit[9]     OR interrupt Enable for ipred_mode_ready
// bit[8]     OR interrupt Enable for mb_info_ready
// bit[7]     AND interrupt Enable Reserved
// bit[6]     AND interrupt Enable for mvd
// bit[5]     AND interrupt Enable for b8_mode
// bit[4]     AND interrupt Enable for mb_skip_run
// bit[3]     AND interrupt Enable for cbp_ready
// bit[2]     AND interrupt Enable for c_ipred_mode_ready
// bit[1]     AND interrupt Enable for ipred_mode_ready
// bit[0]     AND interrupt Enable for mb_info_ready
#define VLC_INT_CONTROL                            ((0x1d30  << 2) + 0xfe320000)
// Bit[31:16] picture_height
// Bit[15:0]  picture_width
#define VLC_PIC_SIZE                               ((0x1d31  << 2) + 0xfe320000)
// [31:16] Reserved
// [15:3] pic_width_in_mbs_minus1
// [2:0]  picture_type
#define VLC_PIC_INFO                               ((0x1d32  << 2) + 0xfe320000)
// Bit[31:16] MB_NR
// Bit[15:8] MBY
// Bit[7:0] MBX
#define VLC_PIC_POSITION                           ((0x1d33  << 2) + 0xfe320000)
// Bit[31] MV_busy
// Bit[30:6] Reserved
// Bit[15] Reserved
// Bit[14] vlc_input_MV_busy
// Bit[13] vlc_input_b8_mode_busy
// Bit[12] vlc_input_mb_skip_run_busy
// Bit[11] vlc_input_cbp_busy
// Bit[10] Reserved
// Bit[9]  Reserved
// Bit[8] vlc_input_mb_info_busy
// Bit[7] Reserved
// Bit[6] mvd
// Bit[5] b8_mode
// Bit[4] mb_skip_run
// Bit[3] cbp
// Bit[2] c_ipred_mode
// Bit[1] ipred_mode
// Bit[0] mb_info ( mb_type, mb_x, mb_y)
#define VLC_INPUT_STATUS                           ((0x1d34  << 2) + 0xfe320000)
// Bit[31:28] detected_mb_type
// Bit[27:16] mb_y
// Bit[15:4]  mb_x
// Bit[3:0]   mb_type
#define VLC_MB_INFO                                ((0x1d35  << 2) + 0xfe320000)
// command 0 -- no pending
// normal command + 1 is pending command
//
// bit 31:28 -- pending command 7
// bit 27:24 -- pending command 6
// bit 23:20 -- pending command 5
// bit 19:16 -- pending command 4
// bit 15:12 -- pending command 3
// bit 11:8  -- pending command 2
// bit  7:4  -- pending command 1
// bit  3:0  -- pending command 0
#define VLC_ENC_PEND_CMD                           ((0x1d36  << 2) + 0xfe320000)
// For I Slice
// Bit[31:16] Reserved
// Bit[15:0] IntraType
#define HENC_TOP_INFO_0                            ((0x1d37  << 2) + 0xfe320000)
#define HENC_LEFT_INFO_0                           ((0x1d38  << 2) + 0xfe320000)
// For I Slice
// Bit[31:24] V_nnz
// Bit[23:16] U_nnz
// Bit[15:0]  Y_nnz
#define HENC_TOP_INFO_1                            ((0x1d39  << 2) + 0xfe320000)
#define HENC_LEFT_INFO_1                           ((0x1d3a  << 2) + 0xfe320000)
// bit[63:0] ipred_mode
#define VLC_IPRED_MODE_HI                          ((0x1d3b  << 2) + 0xfe320000)
#define VLC_IPRED_MODE_LO                          ((0x1d3c  << 2) + 0xfe320000)
// bit[15:8] SE delta quant
// bit[7:0]  UE delta quant
#define VLC_DELTA_QP                               ((0x1d3d  << 2) + 0xfe320000)
// bit[31:16] Reserved
// bit[15:12] Reserved
// bit[11:8] c_ipred_mode
// bit[7:0] cbp
#define VLC_MB_HEADER_INFO                         ((0x1d3e  << 2) + 0xfe320000)
// bit[31:16] mb_skip_run
// bit[15:0]  b8_mode
#define VLC_P_MB_HEADER_INFO                       ((0x1d3f  << 2) + 0xfe320000)
// bit[31]    write_ptr_update
// bit[30]    read_ptr_update
// bit[29:20] coeff_buf_level
// bit[19:10] coeff_buf_write_ptr
// bit[9:0]   coeff_buf_read_ptr
#define VLC_COEFF_BUF_STATUS                       ((0x1d40  << 2) + 0xfe320000)
// bit[31:10] Reserved
// bit[9:0] read_req_addr
#define VLC_COEFF_RD_REQ                           ((0x1d41  << 2) + 0xfe320000)
// bit[20]   - coeff_buf_read_finished
// bit[19]   - coeff_first
// bit[18:4] - coeff_level
// bit[3:0]  - coeff_run
#define VLC_COEFF                                  ((0x1d42  << 2) + 0xfe320000)
// bit[31]    - coeff_info_ready
// bit[30:25] - Reserved
// bit[24:15] - block_begin_addr
// bit[14:11] - trailing_one_sign
// bit[10:6]  - total_coeff
// bit[5:4]   - trailing_ones
// bit[3:0]   - total_zeros
#define VLC_COEFF_INFO                             ((0x1d43  << 2) + 0xfe320000)
// bit[31]    write_ptr_update
// bit[30]    read_ptr_update
// bit[29:25] Reserved
// bit[24:20] dc_buf_level -- 0-16
// bit[19:15] Reserved
// bit[14:10] dc_buf_write_ptr
// bit[9:5]   Reserved
// bit[4:0]   dc_buf_read_ptr
#define VLC_DC_BUF_STATUS                          ((0x1d44  << 2) + 0xfe320000)
// bit[31:10] Reserved
// bit[9:4]   Reserved
// bit[3:0]   read_req_addr
#define VLC_DC_RD_REQ                              ((0x1d45  << 2) + 0xfe320000)
// bit[31:17] - Reserved
// bit[16]   - dc_first
// bit[15:1] - dc_level
// bit[0]    - dc_type  0 - CDC, 1 - LDC
#define VLC_DC                                     ((0x1d46  << 2) + 0xfe320000)
// bit[31]    - dc_info_ready
// bit[30:25] - Reserved
// bit[24:20] - Reserved
// bit[19:15] - dc_idx_begin_addr
// bit[14:11] - dc_trailing_one_sign
// bit[10:6]  - dc_total_coeff
// bit[5:4]   - dc_trailing_ones
// bit[3:0]   - dc_total_zeros
#define VLC_DC_INFO                                ((0x1d47  << 2) + 0xfe320000)
// bit[31:4]  - Reserved
// bit[3:0]   - mv_rw_idx  (auto increment when read/write VLC_MV)
#define VLC_MV_INDEX                               ((0x1d48  << 2) + 0xfe320000)
// bit[31:16] - MVY
// bit[15:0]  - MVX
#define VLC_MV                                     ((0x1d49  << 2) + 0xfe320000)
// bit[31:16] - MVY
// bitp15:0]  - MVX
// Write to HENC_TOP_MV_0 will cause previous U->UL, UR->U, and UR write
// Read will read U MV only
#define HENC_TOP_MV_0                              ((0x1d4a  << 2) + 0xfe320000)
#define HENC_TOP_MV_1                              ((0x1d4b  << 2) + 0xfe320000)
#define HENC_TOP_MV_2                              ((0x1d4c  << 2) + 0xfe320000)
#define HENC_TOP_MV_3                              ((0x1d4d  << 2) + 0xfe320000)
#define HENC_LEFT_MV_0                             ((0x1d4e  << 2) + 0xfe320000)
#define HENC_LEFT_MV_1                             ((0x1d4f  << 2) + 0xfe320000)
#define HENC_LEFT_MV_2                             ((0x1d50  << 2) + 0xfe320000)
#define HENC_LEFT_MV_3                             ((0x1d51  << 2) + 0xfe320000)
// Bit[31:1] Reserved
// Bit[0] top_left_mv_ready
#define TOP_LEFT_READY                             ((0x1d52  << 2) + 0xfe320000)
// Bit[31:16] Reserved
// Bit[15:0] mb_skip_run
#define MB_SKIP_RUN                                ((0x1d53  << 2) + 0xfe320000)
// Bit[31:16] Reserved
// Bit[15]    Reserved
// Bit[14:13] rd_struct // 00 - frame, 10 - top field, 11 - bottom field
// Bit[12:11] wr_struct // 00 - frame, 10 - top field, 11 - bottom field
// Bit[10:5]  mv_buff_id
// Bit[4:0]   mv_ref
#define VLC_HCMD_CONFIG                            ((0x1d54  << 2) + 0xfe320000)
// Bit[9:0] h264_dblk_info
#define VLC_HCMD_DBLK_INFO                         ((0x1d55  << 2) + 0xfe320000)
// Bit[3:0] vlc_dbg_idx
#define VLC_DBG_IDX                                ((0x1d56  << 2) + 0xfe320000)
// Read Only
#define VLC_DBG_READ                               ((0x1d57  << 2) + 0xfe320000)
// [   29] RW jpeg_comp2_ac_table_sel.                                                      Default 0.
// [   28] RW jpeg_comp2_dc_table_sel.                                                      Default 0.
// [26:25] RW jpeg_comp2_cnt_max.                                                           Default 0.
// [   24] RW jpeg_comp2_en. Set 1 if the scan will include component 2 (Cr).               Default 0.
// [   21] RW jpeg_comp1_ac_table_sel.                                                      Default 0.
// [   20] RW jpeg_comp1_dc_table_sel.                                                      Default 0.
// [18:17] RW jpeg_comp1_cnt_max.                                                           Default 0.
// [   16] RW jpeg_comp1_en. Set 1 if the scan will include component 1 (Cb).               Default 0.
// [   13] RW jpeg_comp0_ac_table_sel.                                                      Default 0.
// [   12] RW jpeg_comp0_dc_table_sel.                                                      Default 0.
// [10: 9] RW jpeg_comp0_cnt_max.                                                           Default 0.
// [    8] RW jpeg_comp0_en. Set 1 if the scan will include component 0 (Y).                Default 0.
// [    1] W  jpeg_coeff_init. Write 1 to this bit to initialize JPEG run length encoder.
// [    0] RW jpeg_en. 0=Disable JPEG encoder; 1=Enable JPEG encoder.                       Default 0.
#define VLC_JPEG_CTRL                              ((0x1d58  << 2) + 0xfe320000)
// [   13] RW jpeg_coeff_buf_overfl. Write this bit to 1 to clear overfl.
// [   12] RW jpeg_coeff_buf_undrfl. Write this bit to 1 to clear undrfl.
// [   11] R  jpeg_coeff_buf_full.
// [   10] R  jpeg_coeff_buf_empty.
// [ 8: 0] R  jpeg_coeff_buf_level.
#define VLC_JPEG_COEFF_BUF_STAT                    ((0x1d59  << 2) + 0xfe320000)
// [   16] RW JPEG HUFFMAN table access mode. 0=Write; 1=Read.  Default 1.
// [ 8: 0] RW JPEG HUFFMAN table addr.                          Default 0.
#define VLC_HUFFMAN_ADDR                           ((0x1d5a  << 2) + 0xfe320000)
// [19: 0] RW JPEG HUFFMAN table data.
#define VLC_HUFFMAN_DATA                           ((0x1d5b  << 2) + 0xfe320000)
// bit[31:0] enc_mv_bits - including b8_mode and mvd
#define VLC_ENC_MV_BITS                            ((0x1d5c  << 2) + 0xfe320000)
// bit[31:0] enc_coeff_bits - including cbp, token, trailing_sign, coeff_enc, h264_totzeros, h264_run
#define VLC_ENC_COEFF_BITS                         ((0x1d5d  << 2) + 0xfe320000)
#define VLC_RESERVED_5E                            ((0x1d5e  << 2) + 0xfe320000)
#define VLC_RESERVED_5F                            ((0x1d5f  << 2) + 0xfe320000)
// ----------------------------------------------------------
// CABAC
// ----------------------------------------------------------
// [15]     h264_biari_init
// [14]     h264_cabac_init
// [13:12]  reserved
// [11:10]  picture_ty
// [9:8]    cabac_init_idc  // should be 0 for  I_SLICE
// [7]      reserved
// [6]      cabac_en
// [5:0]    slice_quant
#define VLC_SLICE_QP                               ((0x1d60  << 2) + 0xfe320000)
// For save mvd[12:0] {mvd_y[6:0], mvd_x[5:0]}
#define HENC_TOP_INFO_2                            ((0x1d61  << 2) + 0xfe320000)
#define HENC_LEFT_INFO_2                           ((0x1d62  << 2) + 0xfe320000)
#define HENC_TOP_INFO_3                            ((0x1d63  << 2) + 0xfe320000)
#define HENC_LEFT_INFO_3                           ((0x1d64  << 2) + 0xfe320000)
//
// Closing file:  vlc_regs.h
//
//------------------------------------------------------------------------------
// QDCT module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  qdct_regs.h
//
//========================================================================
//  QDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_QDCT_CBUS_BASE = 0x0f
// -----------------------------------------------
// bit[31:28] - mb_info_state
#define QDCT_STATUS_CTRL                           ((0x1f00  << 2) + 0xfe320000)
// bit[18]    - enable_free_clk_sad_top
// bit[17]    - enable_free_clk_ie_top
// bit[16]    - enable_free_clk_ie_sub
// bit[15]    - enable_free_clk_mc_out
// bit[14]    - enable_free_clk_i_pred_top
// bit[13]    - enable_free_clk_idct_top
// bit[12]    - enable_free_clk_iq_top
// bit[11]    - enable_free_clk_q_top
// bit[10]    - enable_free_clk_dc_buff_8
// bit[9]     - enable_free_clk_dct_top
// bit[8]     - enable_free_clk_mb_info
// bit[7]     - enable_free_clk_mb_buff
// bit[6]     - enable_free_clk_reg
// bit[5]     - ignore_1_include_2nd_half_c
// bit[4]     - ignore_1_include_2nd_half
// bit[3]     - ignore_t_p8x8
// bit[2]     - not_ignore_dc
// bit[1]     - ignore_small_lac_intra
// bit[0]     - disable_fast_zero_block
#define QDCT_CONFIG                                ((0x1f01  << 2) + 0xfe320000)
// bit[31]    - ignore_lac_coeff_en
// bit[30:26] - ignore_lac_coeff_else
// bit[25:21] - ignore_lac_coeff_2
// bit[20:16] - ignore_lac_coeff_1
// bit[15]    - ignore_cac_coeff_en
// bit[14:10] - ignore_cac_coeff_else
// bit[9:5]   - ignore_cac_coeff_2
// bit[4:0]   - ignore_cac_coeff_1
#define IGNORE_CONFIG                              ((0x1f02  << 2) + 0xfe320000)
// bit[31]    - ignore_t_lac_coeff_en
// bit[30:26] - ignore_t_lac_coeff_else
// bit[25:21] - ignore_t_lac_coeff_2
// bit[20:16] - ignore_t_lac_coeff_1
// bit[15]    - ignore_cdc_coeff_en
// bit[14]    - ignore_t_lac_coeff_else_le_3
// bit[13]    - ignore_t_lac_coeff_else_le_4
// bit[12]    - ignore_cdc_only_when_empty_cac_inter
// bit[11]    - ignore_cdc_only_when_one_empty_inter
// bit[10:9]  - ignore_cdc_range_max_inter // 0-0, 1-1, 2,-2, 3-3
// bit[8:7]   - ignore_cdc_abs_max_inter // 0-1, 1-2, 2,-3, 3-4
// bit[6]     - reserved
// bit[5]     - ignore_cdc_only_when_empty_cac_intra
// bit[4]     - ignore_cdc_only_when_one_empty_intra
// bit[3:2]   - ignore_cdc_range_max_intra // 0-0, 1-1, 2,-2, 3-3
// bit[1:0]   - ignore_cdc_abs_max_intra // 0-1, 1-2, 2,-3, 3-4
#define IGNORE_CONFIG_2                            ((0x1f03  << 2) + 0xfe320000)
// --------------------------------------------
// MB DATA DDR Interface
// --------------------------------------------
#define QDCT_MB_START_PTR                          ((0x1f10  << 2) + 0xfe320000)
#define QDCT_MB_END_PTR                            ((0x1f11  << 2) + 0xfe320000)
#define QDCT_MB_WR_PTR                             ((0x1f12  << 2) + 0xfe320000)
#define QDCT_MB_RD_PTR                             ((0x1f13  << 2) + 0xfe320000)
#define QDCT_MB_LEVEL                              ((0x1f14  << 2) + 0xfe320000)
// bit  [31]    disable_mbxy_ie_save
// bit  [30]    no_wait_after_q_cdc
// bit  [29]    ie_start_int_enable
// bit  [28]    ignore_t_p8x8
// bit  [27]    zero_mc_out_null_non_skipped_mb
// bit  [26]    no_mc_out_null_non_skipped_mb
// bit  [25]    mc_out_even_skipped_mb
// bit  [24]    mc_out_wait_cbp_ready
// bit  [23]    mc_out_wait_mb_type_ready
// bit  [22]    i_pred_int_enable
// bit  [21]    intra_sat8_enable
// bit  [20]    ie_sub_enable
// bit  [19]    i_pred_enable
// bit  [18]    iq_enable
// bit  [17]    idct_enable
// bit  [16]    no_zero_coeff_mb
// bit  [15]    add_zero_coeff_block
// bit  [14]    mb_pause_enable
// bit  [13]    q_enable
// bit  [12]    dct_enable
// bit  [11]    ignore_magic_word
// bit  [10]    mb_info_en
// bit  [9]     mb_info_soft_reset
// bit  [8]     mb_always_ready Set to 1 to ignore mb_level blocking DDR read
// bit  [7]     mb_ready_for_transfer (Read Only)
// bit  [6]     data_ready_for_transfer (Read Only)
// bits [5:3]   mb_endian       Set MB Endian inside DDR memory
// bit  [2]     mb_read_busy   Read Only - indicate DDR read busy
// bit  [1]     mb_read_en     Set to 1 to enable reading data from DDR memory
// bit  [0]     mb_soft_reset   Soft reset
#define QDCT_MB_CONTROL                            ((0x1f15  << 2) + 0xfe320000)
// bit 31    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request  // default : 0
// bit 30    A_urgent  // default : 0
// bit 29:24 A_brst_num // default : 0x3f
// bit 23    reserved
// bit 22    read_till_zero
// bit 21:16 A_id  // default : 0x21
// bit 15:0  mb_level_hold // default : 0
#define QDCT_MB_MEM_CTL                            ((0x1f16  << 2) + 0xfe320000)
// bit  [31:24] reserved
// bit  [23:16] vb_buff_level     -- Read only
// bit  [15:8]  vb_buff_wr_point -- RW
// bit  [7:0]   vb_buff_rd_point -- RW
#define QDCT_MB_BUFF                               ((0x1f17  << 2) + 0xfe320000)
// bit [31:0] mb infor data begin magic word - default : 0xa55aaa55
#define QDCT_MB_MAGIC_WORD                         ((0x1f18  << 2) + 0xfe320000)
// Read Only Register
// bit[19]   dct_ready_1
// bit[18]   dct_ready_0
// bit[17]   dct_rd_idx
// bit[16]   dct_wr_idx
// bit[15]   dct_srdy
// bit[14]   dct_rrdy
// bit[13]   Reserved
// bit[12:8] dct_block_number
// bit[7:4]  dct_rw_addr
// bit[3:0]  dct_status
#define QDCT_DCT_STATUS                            ((0x1f19  << 2) + 0xfe320000)
// bit[24:23]  vlc_quant_count
// bit[22:16]  vlc_delta_quant_data
// bit[15:10]  vlc_quant_data
// bit[9:4]    vlc_prev_quant_data
// bit[3:0]    q_status
#define QDCT_Q_STATUS                              ((0x1f1a  << 2) + 0xfe320000)
// bit[31:3] Reserved
// bit[2:0]  picture_type
#define QDCT_PIC_INFO                              ((0x1f1b  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:22] I_pic_quant_c
// bit[21:16] I_pic_quant
// bit[15]    reserved
// bit[14:12] quant_rem_c
// bit[11:8]  quant_per_c
// bit[7]     reserved
// bit[6:4]   quant_rem
// bit[3:0]   quant_per
#define QDCT_Q_QUANT_I                             ((0x1f1c  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:22] P_pic_quant_c
// bit[21:16] P_pic_quant
// bit[15]    reserved
// bit[14:12] quant_rem_c
// bit[11:8]  quant_per_c
// bit[7]     reserved
// bit[6:4]   quant_rem
// bit[3:0]   quant_per
#define QDCT_Q_QUANT_P                             ((0x1f1d  << 2) + 0xfe320000)
// bit[31]    mb_info_pause
// bit[30:16] pause_mby
// bit[15:0]  pause_mbx
#define QDCT_MB_PAUSE_CTL                          ((0x1f1e  << 2) + 0xfe320000)
// bit[31]   top_control_ready_i_pred
// bit[30:28]top_dma_status
// bit[27]   top_control_ready_ie
// bit[26:24]Reserved
// bit[23]   ul_mb
// bit[22]   right_mb
// bit[21]   top_mb
// bit[20]   left_mb
// bit[19:8] mb_x
// bit[7:6]  i_pred_ref_idx_L
// bit[5:4]  i_pred_ref_idx_UL
// bit[3:2]  i_pred_ref_idx_U
// bit[1:0]  i_pred_ref_idx_UR
#define QDCT_TOP_CONTROL                           ((0x1f1f  << 2) + 0xfe320000)
// bit[31:0] top_base_addr - DDR Memory start address for save top Pixel
#define QDCT_TOP_BASE_MEM                          ((0x1f20  << 2) + 0xfe320000)
// bit 15:13 Reserved
// bit 12    A_urgent  // default : 0
// bit 11:6  A_brst_num // default : 0x3f
// bit 5:0   A_id  // default : 0x22
#define QDCT_TOP_MEM_CTL                           ((0x1f21  << 2) + 0xfe320000)
// bit [11:0] top_wrrsp_count
#define QDCT_TOP_WRRSP                             ((0x1f22  << 2) + 0xfe320000)
// Bit[3:0] qdct_dbg_idx
#define QDCT_DBG_IDX                               ((0x1f23  << 2) + 0xfe320000)
// Read Only
#define QDCT_DBG_READ                              ((0x1f24  << 2) + 0xfe320000)
// [19:18] RW jdct_inflow_ctrl. JPEG DCT input flow control.                                Default 0.
//            0=No halt;
//            1=DCT halts request at end of each 8x8 block;
//            2=DCT halts request at end of each MCU.
// [17:16] RW jpeg_coeff_last_sel.                                                          Default 0.
//            Select at which point to finish processing, give update to AmRISC so it can control the next step.
//            0=Mark last coeff at the end of an 8x8 block;
//            1=Mark at the end of an MCU;
//            2=Mark at the end of a scan.
// [   15] RW jpeg_quant_sel_comp2. 0=Comp2 select Quantization table 0; 1=Select table 1.  Default 0.
// [   14] RW jpeg_v_factor_comp2. Component 2's vertical sampling factor.                  Default 0.
// [   13] RW jpeg_h_factor_comp2. Component 2's horizontal sampling factor.                Default 0.
// [   12] RW jpeg_comp2_en. Set 1 if the scan will include component 2 (Cr).               Default 0.
// [   11] RW jpeg_quant_sel_comp1. 0=Comp1 select Quantization table 0; 1=Select table 1.  Default 0.
// [   10] RW jpeg_v_factor_comp1. Component 1's vertical sampling factor.                  Default 0.
// [    9] RW jpeg_h_factor_comp1. Component 1's horizontal sampling factor.                Default 0.
// [    8] RW jpeg_comp1_en. Set 1 if the scan will include component 1 (Cb).               Default 0.
// [    7] RW jpeg_quant_sel_comp0. 0=Comp0 select Quantization table 0; 1=Select table 1.  Default 0.
// [    6] RW jpeg_v_factor_comp0. Component 0's vertical sampling factor.                  Default 0.
// [    5] RW jpeg_h_factor_comp0. Component 0's horizontal sampling factor.                Default 0.
// [    4] RW jpeg_comp0_en. Set 1 if the scan will include component 0 (Y).                Default 0.
// [ 3: 1] RW jdct_intr_sel. JPEG DCT interrupt select.                                     Default 0.
//            0=Disable intr;
//            1=Intr at end of each 8x8 block of DCT input;
//            2=Intr at end of each MCU of DCT input;
//            3=Intr at end of a scan of DCT input;
//            4=Intr at end of each 8x8 block of DCT output;
//            5=Intr at end of each MCU of DCT output;
//            6=Intr at end of a scan of DCT output.
// [    0] RW jpeg_en. 0=Disable JPEG QDCT; 1=Enable JPEG QDCT.                             Default 0.
#define QDCT_JPEG_CTRL                             ((0x1f25  << 2) + 0xfe320000)
// [29:16] RW jpeg_x_end.   Picture X end.      Default 0.
// [13: 0] RW jpeg_x_start. Picture X start.    Default 0.
#define QDCT_JPEG_X_START_END                      ((0x1f26  << 2) + 0xfe320000)
// [29:16] RW jpeg_y_end.   Picture Y end.      Default 0.
// [13: 0] RW jpeg_y_start. Picture Y start.    Default 0.
#define QDCT_JPEG_Y_START_END                      ((0x1f27  << 2) + 0xfe320000)
// [    8] RW JPEG QUANT table access mode. 0=Write; 1=Read.    Default 1.
// [ 5: 0] RW JPEG QUANT table addr.                            Default 0.
#define QDCT_JPEG_QUANT_ADDR                       ((0x1f28  << 2) + 0xfe320000)
// [31: 0] RW JPEG QUANT table data.
#define QDCT_JPEG_QUANT_DATA                       ((0x1f29  << 2) + 0xfe320000)
// [    1] W  resume_jdct.
//            Write 1 to this bit will resume JPEG input engine when previously
//            it is halted by QDCT_JPEG_CTRL.jdct_inflow_ctrl.
// [    0] W  jpeg_sof.
//            Write 1 to this bit will start JPEG input engine.
#define QDCT_JPEG_SOF_RESUME                       ((0x1f2a  << 2) + 0xfe320000)
// [31:30] R  dct_st.       jdct_ctrl state. 0=IDLE; 1=WAIT; 2=DCT_REQ.
// [29:28] R  mfdin_comp.   Current component at pixel request to MFDIN.
// [27:14] R  mfdin_y.      Current Y at pixel request to MFDIN.
// [13: 0] R  mfdin_x.      Current X at pixel request to MFDIN.
#define QDCT_JPEG_DCT_STATUS0                      ((0x1f2b  << 2) + 0xfe320000)
// [15:12] R  JPEG Quant read MEM select.
// [11: 8] R  JPEG DCT2 write MEM select.
// [ 7: 4] R  JPEG DCT2 read MEM select.
// [ 3: 0] R  JPEG DCT1 write MEM select.
#define QDCT_JPEG_DCT_STATUS1                      ((0x1f2c  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff1.  Default 13'h1D90; // 7568 = 4096 * sqrt(2) * (cos(Pi/8) + sin(Pi/8)) // 7569
// [12: 0] RW jdct_coeff0.  Default 13'h16A1; // 5793 = 4096 * sqrt(2)
#define QDCT_JPEG_DCT_COEFF01                      ((0x1f2d  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff3.  Default 13'h0C3F; // 3135 = 4096 * sqrt(2) * (cos(Pi/8) - sin(Pi/8))
// [12: 0] RW jdct_coeff2.  Default 13'h08A9; // 2217 = 4096 * sqrt(2) * sin(Pi/8) // 2215
#define QDCT_JPEG_DCT_COEFF23                      ((0x1f2e  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff5.  Default 13'h046A; // 1130 = 4096 * (cos(3Pi/16) - sin(3Pi/16))
// [12: 0] RW jdct_coeff4.  Default 13'h1631; // 5681 = 4096 * (cos(3Pi/16) + sin(3Pi/16)) // 5682
#define QDCT_JPEG_DCT_COEFF45                      ((0x1f2f  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff7.  Default 13'h0C92; // 3218 = 4096 * (cos(Pi/16) - sin(Pi/16))
// [12: 0] RW jdct_coeff6.  Default 13'h12D0; // 4816 = 4096 * (cos(Pi/16) + sin(Pi/16))
#define QDCT_JPEG_DCT_COEFF67                      ((0x1f30  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff9.  Default 13'h0FB1; // 4017 = 4096 * cos(Pi/16)
// [12: 0] RW jdct_coeff8.  Default 13'h0D4E; // 3406 = 4096 * cos(3Pi/16)
#define QDCT_JPEG_DCT_COEFF89                      ((0x1f31  << 2) + 0xfe320000)
#define QDCT_I_PRED_REF_WR_IDX                     ((0x1f32  << 2) + 0xfe320000)
#define QDCT_I_PRED_REF_WR_DATA                    ((0x1f33  << 2) + 0xfe320000)
// bit[29]  mb_info_latch_no_I16_pred_mode
// bit[28]  ie_dma_mbxy_use_i_pred
// bit[27]  ie_dma_read_write_use_ip_idx
// bit[26]  ie_start_use_top_dma_count
// bit[25]  i_pred_top_dma_rd_mbbot
// bit[24]  i_pred_top_dma_wr_disable
// bit[23]  i_pred_mix
// bit[22]  me_ab_rd_when_intra_in_p
// bit[21]  force_mb_skip_run_when_intra
// bit[20]  mc_out_mixed_type
// bit[19]  ie_start_when_quant_not_full
// bit[18]  mb_info_state_mix
// bit[17]  mb_type_use_mix_result
// bit[16]  me_cb_ie_read_enable
// bit[15]  ie_cur_data_from_me
// bit[14]  rem_per_use_table
// bit[13]  q_latch_int_enable
// bit[12]  q_use_table
// bit[11]  q_start_wait
// bit[10]  LUMA_16_LEFT_use_cur
// bit[9]   DC_16_LEFT_SUM_use_cur
// bit[8]   c_ref_ie_sel_cur
// bit[7]   c_ipred_perfect_mode
// bit[6]   ref_ie_ul_sel 0-old, 1-use next_set
// bit[5]   mb_type_use_ie_result
// bit[4]   detect_I16_from_I4
// bit[3]   ie_not_wait_ref_busy
// bit[2]   ie_I16_enable
// bit[1:0] ie_done_sel (0, 1, 2, -1)
#define QDCT_ADV_CONFIG                            ((0x1f34  << 2) + 0xfe320000)
// bit [31:16] I16x16_weight
// bit [15:0]  I4x4_weight
#define IE_WEIGHT                                  ((0x1f35  << 2) + 0xfe320000)
// bit [31]  reserved
// bit [30] q_I16MB
// bit [29]  reserved
// bit [28]  reserved
// bit [27:23] quant_table_addr I4MB:[0,7], I16MB:[8:15], INTER:[16:23], Reserved:[24:31]
// bit [22]    quant_table_addr_update(when notupdate_rem_per) (read is arb_result : q_intra)
// bit [21:19] quant_rem_c
// bit [18:16] quant_rem_y
// bit [15:12] quant_per_c
// bit [11:8]  quant_per_y
// bit [7:2] quant
// bit [1] update_rem_per
// bit [0] clear_wait_status
#define Q_QUANT_CONTROL                            ((0x1f36  << 2) + 0xfe320000)
#define MBBOT_EVEN_ADDR                            ((0x1f37  << 2) + 0xfe320000)
#define MBBOT_ODD_ADDR                             ((0x1f38  << 2) + 0xfe320000)
// bit [29:24] quant_table_data_3
// bit [21:16] quant_table_data_2
// bit [13:8]  quant_table_data_1
// bit [5:0]   quant_table_data_0
#define QUANT_TABLE_DATA                           ((0x1f39  << 2) + 0xfe320000)
// bit [31:16] ie_sad_offset_I16
// bit [15:0] ie_sad_offset_I4
#define SAD_CONTROL_0                              ((0x1f3a  << 2) + 0xfe320000)
// bit [31]     sad_soft_reset
// bit [30:27]  reserved
// bit [26:24]  ie_sad_shift_I16
// bit [22:20]  ie_sad_shift_I4
// bit [18:16]  me_sad_shift_INTER
// bit [15:0]   me_sad_offset_INTER
#define SAD_CONTROL_1                              ((0x1f3b  << 2) + 0xfe320000)
// bit [31]     vlc_quant_rd_ptr
// bit [30]     vlc_quant_rd_ptr_update
// bit [29]     vlc_quant_wr_ptr
// bit [28]     vlc_quant_wr_ptr_update
// bit [27:26]  reserved
// bit [25:19]  vlc_delta_quant_1
// bit [18:13]  vlc_quant_1
// bit [12:6]   vlc_delta_quant_0
// bit [5:0]    vlc_quant_0
#define QDCT_VLC_QUANT_CTL_0                       ((0x1f3c  << 2) + 0xfe320000)
// bit [31:30]  me_sad_rd_idx
// bit [29]     me_sad_rd_idx_update
// bit [28:27]  me_sad_wr_idx
// bit [26]     me_sad_wr_idx_update
// bit [25:24]  ie_sad_rd_idx
// bit [23]     ie_sad_rd_idx_update
// bit [22:21]  ie_sad_wr_idx
// bit [20]     ie_sad_wr_idx_update
// bit [19:12]  Reserved
// bit [11:6]   vlc_max_delta_q_neg
// bit [5:0]    vlc_max_delta_q_pos
#define QDCT_VLC_QUANT_CTL_1                       ((0x1f3d  << 2) + 0xfe320000)
// bit[4] jdct_int
// bit[3] quant_latch
// bit[2] me_done
// bit[1] ie_start
// bit[0] i_pred_start
#define QDCT_INT_STATUS                            ((0x1f3e  << 2) + 0xfe320000)
// bit[3]   mix_i_pred_wait_left_en
// bit[2:0] mc_pending_mb_count
#define QDCT_MIX_I_PRED_STATUS                     ((0x1f3f  << 2) + 0xfe320000)
// IE/ME share same cbus_base as QDCT
//
// bit[31]  active_ur_block
// bit[30]  active_ul_block
// bit[21]  disable_HENC_V_PRED_16
// bit[20]  disable_HENC_H_PRED_16
// bit[19]  disable_HENC_DC_PRED_16
// bit[18]  disable_HENC_HENC_HOR_UP_PRED
// bit[17]  disable_HENC_VERT_LEFT_PRED
// bit[16]  disable_HENC_HENC_HOR_DOWN_PRED
// bit[15]  disable_HENC_VERT_RIGHT_PRED
// bit[14]  disable_HENC_DIAG_DOWN_RIGHT_PRED
// bit[13]  disable_HENC_DIAG_DOWN_LEFT_PRED
// bit[12]  disable_HENC_DC_PRED
// bit[11]  disable_HENC_HOR_PRED
// bit[10]  disable_HENC_VERT_PRED
// bit[9]   ie_c_wait_ie_pause
// bit[8:4] max_ie_result_buff_count
// bit[3]   ie_wait_for_ie_result  // use for (max_ie_result_buff_count == 0) to wait every block
// bit[2]   reserved
// bit[1]   ie_enable
// bit[0]   ie_soft_reset
#define IE_CONTROL                                 ((0x1f40  << 2) + 0xfe320000)
// bit[31:12] Reserved
// bit[11:0]  mb_y
#define IE_MB_POSITION                             ((0x1f41  << 2) + 0xfe320000)
// bit[31:16] me_skip_run
// bit[15:8]  reserved
// bit [7:4]  me_b8_mode
// bit [3:0]  ie_me_mb_type
#define IE_ME_MB_INFO                              ((0x1f42  << 2) + 0xfe320000)
// bit[3]   ie_result_buff_enable
// bit[2]   ie_result_buff_soft_reset
// bit[1]   sad_enable
// bit[0]   ie_sad_soft_reset
#define SAD_CONTROL                                ((0x1f43  << 2) + 0xfe320000)
// bit[31:16] - ie_result_buff_count - read only
// bit[14:12] -current_ie_result (pred_mode) - read only
// bit[11]  top_control_data_buff_wr_ptr - rd/wr
// bit[10]  top_control_data_buff_rd_ptr - rd/wr
// bit[9:5] ie_result_buff_wr_ptr        - rd/wr
// bit[4:0] ie_result_buff_rd_ptr        - rd/wr
#define IE_RESULT_BUFFER                           ((0x1f44  << 2) + 0xfe320000)
// bit[63:0] ie_i4_pred_mode
#define IE_I4_PRED_MODE_HI                         ((0x1f45  << 2) + 0xfe320000)
#define IE_I4_PRED_MODE_LO                         ((0x1f46  << 2) + 0xfe320000)
// bit [31:9] reserved
// bit [8:4] i_pred_block_number
// bit [3:0] ie_c_pred_mode
#define IE_C_PRED_MODE                             ((0x1f47  << 2) + 0xfe320000)
// 31:16 - Left, 0-select ie_pixel, 1-select mc_data_out
// 15:0  - Top,  0-select ie_pixel, 1-select mc_data_out
#define IE_CUR_REF_SEL                             ((0x1f48  << 2) + 0xfe320000)
// bit[31]  enable_f_skip_1_step_3
// bit[30]  enable_f_skip_1_step_2
// bit[29]  enable_f_skip_1_step_1
// bit[28]  step_3_enable
// bit[27]  step_2_sub_pixel
// bit[26]  always_f_skip_step_3
// bit[25]  always_f_skip_step_2
// bit[24]  always_f_skip_step_1
// bit[23]  half_pixel_only
// bit[22:13] reserved
// bit[12]  adv_mv_enable
// bit[11]  sad_short_valid
// bit[10:9] mv_flexible_ctl 00:0x40, 01:0x80, 10:0xc0, 11 : 0x100
// bit[8]   no_md_ab_rd
// bit[7]   use_dct_state
// bit[6]   enable_free_clk_me_ctl
// bit[5]   enable_free_clk_me_ab
// bit[4]   enable_free_clk_me_cb
// bit[3]   reserved
// bit[2]   me_done_int_enable
// bit[1]   me_enable
// bit[0]   me_soft_reset
#define ME_CONTROL                                 ((0x1f49  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:16] me_start_mby
// bit[15:12] Reserved
// bit[11:0]  me_start_mbx
#define ME_START_POSITION                          ((0x1f4a  << 2) + 0xfe320000)
// bit [31:28] me_status - Read only
// bit [27:24] me_cb_status  // current buffer
// bit [23:20] me_ab_status  // anc buffer
// bit [19]    Reserved
// bit [18:16] me_ab_wr_ptr  // read only
// bit [15:4]  me_last_mbx
// bit [3:1]   me_ab_rd_ptr  // read only
// bit [0]     me_action
#define ME_STATUS                                  ((0x1f4b  << 2) + 0xfe320000)
// all Read-only
// bit [31:28] Reserved
// bit [27:16] me_ab_mbx
// bit [15:14] me_cb_wr_ptr
// bit [13:12] me_cb_rd_ptr
// bit [11:0]  me_cb_mbx
#define ME_DEBUG                                   ((0x1f4c  << 2) + 0xfe320000)
// bit[29:24] step_3_skip_line
// bit[23:18] step_2_skip_line
// bit[17:12] step_1_skip_line
// bit[11:6]  step_0_skip_line
// bit[5:0]   read_skip_line
#define ME_SKIP_LINE                               ((0x1f4d  << 2) + 0xfe320000)
// bit 15:13 Reserved
// bit 12    A_urgent  // default : 0
// bit 11:6  A_brst_num // default : 0x3f
// bit 5:0   A_id  // default : 0x23
#define ME_AB_MEM_CTL                              ((0x1f4e  << 2) + 0xfe320000)
// bit[31:24] anc_pic_canvas
// bit[23:12] max_me_mby_num
// bit[11:0]  max_me_mbx_num
#define ME_PIC_INFO                                ((0x1f4f  << 2) + 0xfe320000)
// bit [23:12] me_sad_enough_1
// bit [11:0]  me_sad_enough_0
#define ME_SAD_ENOUGH_01                           ((0x1f50  << 2) + 0xfe320000)
// bit [25:12] adv_mv_8x8_enough
// bit [11:0]  me_sad_enough_2
#define ME_SAD_ENOUGH_23                           ((0x1f51  << 2) + 0xfe320000)
// bit [21:10] me_step0_big_sad
// bit [9:5] me_step0_close_mv_y
// bit [4:0] me_step0_close_mv_x
#define ME_STEP0_CLOSE_MV                          ((0x1f52  << 2) + 0xfe320000)
// bit[31:24] force_skip_sad_3
// bit[23:16] force_skip_sad_2
// bit[15:08] force_skip_sad_1
// bit[07:00] force_skip_sad_0
#define ME_F_SKIP_SAD                              ((0x1f53  << 2) + 0xfe320000)
// bit[31:24] force_skip_weight_3
// bit[23:16] force_skip_weight_2
// bit[15:08] force_skip_weight_1
// bit[07:00] force_skip_weight_0
#define ME_F_SKIP_WEIGHT                           ((0x1f54  << 2) + 0xfe320000)
// Merge when (
//              (flex & me_merge_flex_en) |
//              (big_sad & me_merge_sad_en)|
//              ((~me_merge_flex_en)&(~me_merge_sad_en))
//            ) &
//            ( small_mv_diff |(~me_merge_small_mv_en))
//            & (me_merge_flex_en | me_merge_sad_en | me_merge_small_mv_en)
// bit[31]   me_merge_mv_en_16
// bit[30]   me_merge_small_mv_en_16
// bit[29]   me_merge_flex_en_16
// bit[28]   me_merge_sad_en_16
// bit[27]   me_merge_mv_en_8
// bit[26]   me_merge_small_mv_en_8
// bit[25]   me_merge_flex_en_8
// bit[24]   me_merge_sad_en_8
// bit[23:18] me_merge_mv_diff_16
// bit[17:12] me_merge_mv_diff_8
// bit[11:0] me_merge_min_sad
#define ME_MV_MERGE_CTL                            ((0x1f55  << 2) + 0xfe320000)
// bit[31:24] mv_step_weight_1
// bit[23:16] mv_pre_weight_1
// bit [15:0] mv_step_weight_0
// bit[7:0]   mv_pre_weight_0
#define ME_MV_WEIGHT_01                            ((0x1f56  << 2) + 0xfe320000)
// bit[31:24] mv_step_weight_3 (mv_step_weight_1_2nd)
// bit[23:16] mv_pre_weight_3 (mv_pre_weight_1_2nd)
// bit[15:8]  mv_step_weight_2
// bit[7:0]   mv_pre_weight_2
#define ME_MV_WEIGHT_23                            ((0x1f57  << 2) + 0xfe320000)
// bit[31:24] me_sad_range_inc_3
// bit[23:16] me_sad_range_inc_2
// bit[15:8] me_sad_range_inc_1
// bit[7:0] me_sad_range_inc_0
#define ME_SAD_RANGE_INC                           ((0x1f58  << 2) + 0xfe320000)
// bit[31:19]  reserved
// bit[18]     sub_relative_any_1_en
// bit[17]     sub_relative_any_2_en
// bit[16]     sub_relative_any_3_en
// bit[15]     sub_relative_any_4_en
// bit[14]     sub_relative_any_h_en
// bit[13]     sub_make_non_flex_fix
// bit[12]     sub_make_big_non_flex_fix
// bit[11:8]   sub_normal_mv_diff_16
// bit[7:4]    sub_normal_mv_diff_8
// bit[3:2]    Reserved
// bit[1]      sub_merge_enable_16
// bit[0]      sub_merge_enable_8
#define ME_SUB_MERGE_CTL                           ((0x1f59  << 2) + 0xfe320000)
// bit[31:28]  sub_ref_mv_diff_near
// bit[27:24]  sub_ref_mv_diff_near_flex
// bit[23:20]  sub_ref_mv_diff
// bit[19:16]  sub_ref_mv_diff_flex
// bit[15:8]   sub_ref_mv_near_weight
// bit[7:0]    sub_ref_mv_weight
#define ME_SUB_REF_MV_CTL                          ((0x1f5a  << 2) + 0xfe320000)
// bit[31:24]  sub_weight_max_sad
// bit[23:16]  sub_any_range_sad
// bit[15:8]   sub_any_min_sad
// bit[7:0]    sub_any_max_sad
#define ME_SUB_ANY_WEIGHT_SAD                      ((0x1f5b  << 2) + 0xfe320000)
// bit[31:24]  sub_fix_sad
// bit[23:16]  sub_fix_diff_sad
// bit[15:8]   sub_sad_flex_adj
// bit[7:0]    sub_big_non_flex_fix_sad
#define ME_SUB_FIX_SAD                             ((0x1f5c  << 2) + 0xfe320000)
// bit[31:24]  sub_fix_min_sad
// bit[23:16]  sub_fix_min_diff_sad
// bit[15:8]   sub_fix_min_sad_2
// bit[7:0]    sub_fix_min_diff_sad_2
#define ME_SUB_FIX_MIN_SAD                         ((0x1f5d  << 2) + 0xfe320000)
// bit[31:24]  sub_snap_to_ref_max_sad
// bit[23]     sub_snap_to_ref_non_flex
// bit[22:16]  sub_snap_to_ref_mv_diff
// bit[15:4]   sub_glitch_mv_sad
// bit[3:0]    sub_glitch_mv_diff
#define ME_SUB_SNAP_GLITCH                         ((0x1f5e  << 2) + 0xfe320000)
// bit[31:20]  sad_act_limit
// bit[19:8]   s_a_any_sad
// bit[7]      Reserved
// bit[6:5]    sub_merge_method
// bit[4]      use_sub_act_result
// bit[3]      s_a_rnd
// bit[2]      Reserved
// bit[1]      sub_act_en_16
// bit[0]      sub_act_en
#define ME_SUB_ACT_CTL                             ((0x1f5f  << 2) + 0xfe320000)
// bit[31:16]  reserved
// bit[15:0]   me_weight
#define ME_WEIGHT                                  ((0x1f60  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_0
// bit[21]  ie_sad_ready_0
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_0
// bit[15:0] me_sad_0
#define ME_SAD_0                                   ((0x1f61  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_1
// bit[21]  me_sad_ready_1
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_1
// bit[15:0] me_sad_1
#define ME_SAD_1                                   ((0x1f62  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_2
// bit[21]  me_sad_ready_2
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_2
// bit[15:0] me_sad_2
#define ME_SAD_2                                   ((0x1f63  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_3
// bit[21]  me_sad_ready_3
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_3
// bit[15:0] me_sad_3
#define ME_SAD_3                                   ((0x1f64  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_0
// bit[21]  ie_sad_ready_0
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_0
#define IE_SAD_0                                   ((0x1f65  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_1
// bit[21]  ie_sad_ready_1
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_1
#define IE_SAD_1                                   ((0x1f66  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_2
// bit[21]  ie_sad_ready_2
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_2
#define IE_SAD_2                                   ((0x1f67  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_3
// bit[21]  ie_sad_ready_3
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_3
#define IE_SAD_3                                   ((0x1f68  << 2) + 0xfe320000)
// bit[31]   enable_large_diff_16x8
// bit[30]   enable_large_diff_8x16
// bit[29:16] adv_mv_8x8_weight
// bit[15:14] reserved
// bit[13:0] adv_mv_4x4x4_weight
#define ADV_MV_CTL0                                ((0x1f69  << 2) + 0xfe320000)
// bit[31:16] adv_mv_16x16_weight
// bit[15]   enable_large_diff_16x16
// bit[14:0] adv_mv_16_8_weight
#define ADV_MV_CTL1                                ((0x1f6a  << 2) + 0xfe320000)
#define ADV_MV_CTL2                                ((0x1f6b  << 2) + 0xfe320000)
// bit[31]    v3_skip_enable
// bit[30]    v3_step_1_weight_enable // for step1, will only use pre_weight for block0, only step_weight for block 1,2,3
// bit[29]    v3_l2_skip_only_use_l2_sad // set to 1 may allow l1 maybe not skip
// bit[28]    v3_mv_sad_weight_enable
// bit[27]    v3_ipred_type_enable
// bit[25:12] force_skip_sad_1
// bit[11:0]  force_skip_sad_0
#define V3_SKIP_CONTROL                            ((0x1f6c  << 2) + 0xfe320000)
// bit[18:16] top_ipred_type_count
// bit[15:14] Reserved
// bit[13:12] top_ipred_type_rd_idx
// bit[11:10] top_ipred_type_wr_idx
// bit[9]   left_ipred_type_ready
// bit[8]   top_ipred_type_ready
// bit[7:6] left_mv_idx
// bit[5:4] top_mv_idx
// bit[3] - left_mv_ready
// bit[2:0] top_mv_ready
#define V3_TOP_LEFT_CTL                            ((0x1f6d  << 2) + 0xfe320000)
#define V3_TOP_MV                                  ((0x1f6e  << 2) + 0xfe320000)
#define V3_LEFT_MV                                 ((0x1f6f  << 2) + 0xfe320000)
// bit[31:30] reserved
// bit[29:16] v3_skip_weight_1
// bit[15:12] reserved
// bit[11:0]  v3_skip_weight_0
#define V3_SKIP_WEIGHT                             ((0x1f70  << 2) + 0xfe320000)
// bit[31:28] reserved
// bit[27:16] v3_l1_f_skip_max_sad
// bit[15:12] reserved
// bit[11:0]  v3_l1_skip_max_sad
#define V3_L1_SKIP_MAX_SAD                         ((0x1f71  << 2) + 0xfe320000)
// bit[31:16] force_skip_sad_2
// bit[15:0]  v3_skip_weight_2
#define V3_L2_SKIP_WEIGHT                          ((0x1f72  << 2) + 0xfe320000)
// bit[21:16] v3_mv_sad_table_addr 0-15 table_step_0
// bit[11:0]  v3_mv_sad
#define V3_MV_SAD_TABLE                            ((0x1f73  << 2) + 0xfe320000)
// [31:16] v3_ie_f_zero_sad_i16
// [15:0]  v3_ie_f_zero_sad_i4
#define V3_F_ZERO_CTL_0                            ((0x1f74  << 2) + 0xfe320000)
// [25]    v3_no_ver_when_top_zero_en
// [24]    v3_no_hor_when_left_zero_en
// [23:16] v3_max_I16_H_num    // 0 means no break
// [15:0]  v3_me_f_zero_sad
#define V3_F_ZERO_CTL_1                            ((0x1f75  << 2) + 0xfe320000)
#define V3_TOP_INTRA_INFO                          ((0x1f76  << 2) + 0xfe320000)
#define V3_LEFT_INTRA_INFO                         ((0x1f77  << 2) + 0xfe320000)
// [31:24]  C_ipred_weight_H
// [23:16]  C_ipred_weight_V
// [15:8]   I4_ipred_weight_else
// [7:0]    I4_ipred_weight_most
#define V3_IPRED_TYPE_WEIGHT_0                     ((0x1f78  << 2) + 0xfe320000)
// [31:24]  I16_ipred_weight_DC
// [23:16]  I16_ipred_weight_H
// [15:8]   I16_ipred_weight_V
// [7:0]    C_ipred_weight_DC
#define V3_IPRED_TYPE_WEIGHT_1                     ((0x1f79  << 2) + 0xfe320000)
// [31:16]  v3_left_small_max_me_sad
// [15:0]   v3_left_small_max_ie_sad
#define V3_LEFT_SMALL_MAX_SAD                      ((0x1f7a  << 2) + 0xfe320000)
// (qr==7) & (qp==15) means force zero block
// [31:26]  v4_force_q_r_intra
// [25:20]  v4_force_q_r_inter
// [19]     v4_force_q_y_enable
// [18:16]  v4_force_qr_y
// [15:12]  v4_force_qp_y
// [11:0]   v4_force_skip_sad
#define V4_FORCE_SKIP_CFG                          ((0x1f7b  << 2) + 0xfe320000)
// v5 Complexity // Y(256 pixel per MB) and C(128 pixel per MB)
// For every 4x4 block, calculate average and Add abs(pixel-average) together
// bit[31:16] v5_diff_sum_C
// bit[15:0]  v5_diff_sum_Y
#define V5_MB_DIFF_SUM                             ((0x1f7c  << 2) + 0xfe320000)
// bit[31:24] v5_small_diff_cnt_C
// bit[23:16] v5_small_diff_C
// bit[15:8]  v5_small_diff_cnt_Y
// bit[7:0]   v5_small_diff_Y
#define V5_SMALL_DIFF_CNT                          ((0x1f7d  << 2) + 0xfe320000)
// bit[31:29] Reserved
// bit[28:24] v5_simple_block_cnt // 0 -15 Y 16-23 C
// bit[23:20] v5_simple_pixel_cnt
// bit[19:18] v5_simple_dq_wr_ptr
// bit[17:16] v5_simple_dq_rd_ptr
// bit[15:12] v5_simple_dq (Read Only)
// bit[11:8]  v5_simple_me_weight(Read Only)
// bit[7] v5_use_small_diff_cnt
// bit[6] v5_simple_mb_inter_all_en
// bit[5] v5_simple_mb_inter_8x8_en
// bit[4] v5_simple_mb_inter_16_8_en
// bit[3] v5_simple_mb_inter_16x16_en
// bit[2] v5_simple_mb_intra_en
// bit[1] v5_simple_mb_C_en
// bit[0] v5_simple_mb_Y_en
#define V5_SIMPLE_MB_CTL                           ((0x1f7e  << 2) + 0xfe320000)
// bit[31:28] v5_simple_dq_shift
// bit[27:24] v5_simple_dq_6(-7 to +7)
// bit[23:20] v5_simple_dq_5(-7 to +7)
// bit[19:16] v5_simple_dq_4(-7 to +7)
// bit[15:12] v5_simple_dq_3(-7 to +7)
// bit[11:08] v5_simple_dq_2(-7 to +7)
// bit[07:04] v5_simple_dq_1(-7 to +7)
// bit[03:00] v5_simple_dq_0(-7 to +7)
#define V5_SIMPLE_MB_DQUANT                        ((0x1f7f  << 2) + 0xfe320000)
// bit[31:28] v5_simple_me_weight_shift
// bit[27:24] v5_simple_me_weight_6(-7 to +7)
// bit[23:20] v5_simple_me_weight_5(-7 to +7)
// bit[19:16] v5_simple_me_weight_4(-7 to +7)
// bit[15:12] v5_simple_me_weight_3(-7 to +7)
// bit[11:08] v5_simple_me_weight_2(-7 to +7)
// bit[07:04] v5_simple_me_weight_1(-7 to +7)
// bit[03:00] v5_simple_me_weight_0(-7 to +7)
#define V5_SIMPLE_MB_ME_WEIGHT                     ((0x1f80  << 2) + 0xfe320000)
//
// Closing file:  qdct_regs.h
//
//------------------------------------------------------------------------------
// HCODEC MDEC module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hcodec_mdec_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_HDEC_CBUS_BASE = 0x09
// -----------------------------------------------
//`define HCODEC_MC_CTRL_REG         8'h00
//`define HCODEC_MC_MB_INFO          8'h01
//`define HCODEC_MC_PIC_INFO         8'h02
//`define HCODEC_MC_HALF_PEL_ONE     8'h03
//`define HCODEC_MC_HALF_PEL_TWO     8'h04
//`define HCODEC_POWER_CTL_MC        8'h05
//
//`define HCODEC_MC_CMD			    8'h06
//`define HCODEC_MC_CTRL0			8'h07
//`define HCODEC_MC_PIC_W_H  	    8'h08
//`define HCODEC_MC_STATUS0		    8'h09
//`define HCODEC_MC_STATUS1		    8'h0a
//`define HCODEC_MC_CTRL1			8'h0b
//`define HCODEC_MC_MIX_RATIO0	    8'h0c
//`define HCODEC_MC_MIX_RATIO1	    8'h0d
//`define HCODEC_MC_DP_MB_XY  	    8'h0e     //read only
//`define HCODEC_MC_OM_MB_XY  	    8'h0f     //read only
//
//`define HCODEC_MC_MPORT_CTRL  	    8'h40
//`define HCODEC_MC_MPORT_DAT  	    8'h41
//`define HCODEC_MC_WT_PRED_CTRL  	8'h42
//`define HCODEC_MC_MBBOT_ST_EVEN_ADDR 8'h44
//`define HCODEC_MC_MBBOT_ST_ODD_ADDR 8'h45
//`define HCODEC_MC_DPDN_MB_XY        8'h46    //read only
//`define HCODEC_MC_OMDN_MB_XY        8'h47    //read only
//`define HCODEC_MC_HCMDBUF_H        8'h48
//`define HCODEC_MC_HCMDBUF_L        8'h49
//`define HCODEC_MC_HCMD_H           8'h4a     //read only
//`define HCODEC_MC_HCMD_L           8'h4b     //read only
//`define HCODEC_MC_IDCT_DAT         8'h4c
//
//`define HCODEC_MC_CTRL_GCLK_CTRL   8'h4d
//`define HCODEC_MC_OTHER_GCLK_CTRL  8'h4e
//
////Bit 29:24, mbbot thread ID and token
////Bit 21:16, mc read/write thread ID and token
////Bit 13:8,  mbbot pre-arbiter burst number
////Bit 5:0,   mc pre-arbiter burst number
//`define HCODEC_MC_CTRL2            8'h4f
//
//// `define HCODEC_DBLK_QUANT            8'h76 // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//
////`define HCODEC_ANC1_CANVAS_ADDR      8'h80
////`define HCODEC_ANC2_CANVAS_ADDR      8'h81
//
////`define HCODEC_REC_CANVAS_ADDR       8'h89
//
////`define HCODEC_MDEC_PIC_W          8'h8c
////`define HCODEC_MDEC_PIC_H          8'h8d
//`define HCODEC_MDEC_PIC_DC_CTRL    8'h8e
//`define HCODEC_MDEC_PIC_DC_STATUS  8'h8f
//
//`define HCODEC_ANC0_CANVAS_ADDR      8'h90
//`define HCODEC_ANC1_CANVAS_ADDR      8'h91
//`define HCODEC_ANC2_CANVAS_ADDR      8'h92
//`define HCODEC_ANC3_CANVAS_ADDR      8'h93
//`define HCODEC_ANC4_CANVAS_ADDR      8'h94
//`define HCODEC_ANC5_CANVAS_ADDR      8'h95
//`define HCODEC_ANC6_CANVAS_ADDR      8'h96
//`define HCODEC_ANC7_CANVAS_ADDR      8'h97
//`define HCODEC_ANC8_CANVAS_ADDR      8'h98
//`define HCODEC_ANC9_CANVAS_ADDR      8'h99
//`define HCODEC_ANC10_CANVAS_ADDR     8'h9a
//`define HCODEC_ANC11_CANVAS_ADDR     8'h9b
//`define HCODEC_ANC12_CANVAS_ADDR     8'h9c
//`define HCODEC_ANC13_CANVAS_ADDR     8'h9d
//`define HCODEC_ANC14_CANVAS_ADDR     8'h9e
//`define HCODEC_ANC15_CANVAS_ADDR     8'h9f
//`define HCODEC_ANC16_CANVAS_ADDR     8'ha0
//`define HCODEC_ANC17_CANVAS_ADDR     8'ha1
//`define HCODEC_ANC18_CANVAS_ADDR     8'ha2
//`define HCODEC_ANC19_CANVAS_ADDR     8'ha3
//`define HCODEC_ANC20_CANVAS_ADDR     8'ha4
//`define HCODEC_ANC21_CANVAS_ADDR     8'ha5
//`define HCODEC_ANC22_CANVAS_ADDR     8'ha6
//`define HCODEC_ANC23_CANVAS_ADDR     8'ha7
//`define HCODEC_ANC24_CANVAS_ADDR     8'ha8
//`define HCODEC_ANC25_CANVAS_ADDR     8'ha9
//`define HCODEC_ANC26_CANVAS_ADDR     8'haa
//`define HCODEC_ANC27_CANVAS_ADDR     8'hab
//`define HCODEC_ANC28_CANVAS_ADDR     8'hac
//`define HCODEC_ANC29_CANVAS_ADDR     8'had
//`define HCODEC_ANC30_CANVAS_ADDR     8'hae
//`define HCODEC_ANC31_CANVAS_ADDR     8'haf
//
//`define HCODEC_DBKR_CANVAS_ADDR      8'hb0
//`define HCODEC_DBKW_CANVAS_ADDR      8'hb1
//`define HCODEC_REC_CANVAS_ADDR       8'hb2
//
////28:24, read/write, current canvas idx, used in h264 only now
////23:0, read only, current canvas address, 23:16, Cr canvas addr, 15:8, Cb canvas addr, 7:0, Y  canvas addr
//`define HCODEC_CURR_CANVAS_CTRL      8'hb3
//
//`define HCODEC_MDEC_PIC_DC_THRESH    8'hb8
//`define HCODEC_MDEC_PICR_BUF_STATUS  8'hb9
//`define HCODEC_MDEC_PICW_BUF_STATUS  8'hba
//`define HCODEC_MCW_DBLK_WRRSP_CNT    8'hbb
//
//`define HCODEC_AV_SCRATCH_0          8'hc0
//`define HCODEC_AV_SCRATCH_1          8'hc1
//`define HCODEC_AV_SCRATCH_2          8'hc2
//`define HCODEC_AV_SCRATCH_3          8'hc3
//`define HCODEC_AV_SCRATCH_4          8'hc4
//`define HCODEC_AV_SCRATCH_5          8'hc5
//`define HCODEC_AV_SCRATCH_6          8'hc6
//`define HCODEC_AV_SCRATCH_7          8'hc7
//`define HCODEC_AV_SCRATCH_8          8'hc8
//`define HCODEC_AV_SCRATCH_9          8'hc9
//`define HCODEC_AV_SCRATCH_A          8'hca
//`define HCODEC_AV_SCRATCH_B          8'hcb
//`define HCODEC_AV_SCRATCH_C          8'hcc
//`define HCODEC_AV_SCRATCH_D          8'hcd
//`define HCODEC_AV_SCRATCH_E          8'hce
//`define HCODEC_AV_SCRATCH_F          8'hcf
//`define HCODEC_AV_SCRATCH_G          8'hd0
//`define HCODEC_AV_SCRATCH_H          8'hd1
//`define HCODEC_AV_SCRATCH_I          8'hd2
//`define HCODEC_AV_SCRATCH_J          8'hd3
//`define HCODEC_AV_SCRATCH_K          8'hd4
//`define HCODEC_AV_SCRATCH_L          8'hd5
//`define HCODEC_AV_SCRATCH_M          8'hd6
//`define HCODEC_AV_SCRATCH_N          8'hd7
//
//// bit[29:24] A_brst_num_co_mb
//// bit[21:16] A_id_co_mb
//// bit[11:0] wrrsp_count_co_mb
//`define HCODEC_WRRSP_CO_MB           8'hd8
//// bit[29:24] A_brst_num_dcac
//// bit[21:16] A_id_dcac
//// bit[11:0] wrrsp_count_dcac
//`define HCODEC_WRRSP_DCAC            8'hd9
//
////======================================
////  MC Control Register Bits
////
////======================================
//// For bits, just copy the defines...don't translate to addresses
//    `define HCODEC_MC_ENABLE	    16'h0001
//    //`define MC_RESET	    16'h0002
//    `define HCODEC_SKIP_MB		    16'h0004
//
////======================================
////  MB Info Register Bits
////
////======================================
//    `define HCODEC_INTRA_MB	    16'h0001
//
//    `define HCODEC_BWD_PRED	    16'h0004
//    `define HCODEC_FWD_PRED	    16'h0008
//
//    `define HCODEC_FLD_MOT		    16'h0100
//    `define HCODEC_FRM_16x8_MOT	16'h0200
//    `define HCODEC_DUAL_PRM_MOT	16'h0300
//
//    `define HCODEC_FRM_DCT		    16'h0000	    // Bit 10
//    `define HCODEC_FLD_DCT		    16'h0400
//
////======================================
////  MB Info Register Bits
////
////======================================
//    `define HCODEC_I_PIC		    16'h0001
//    `define HCODEC_P_PIC		    16'h0002
//    `define HCODEC_B_PIC		    16'h0003
//
//    `define HCODEC_FLD_PIC		    16'h0000	    // Bit 8
//    `define HCODEC_FRM_PIC		    16'h0100
//
////========================================================================
//// DBLK Register:  12'h950 - 12'h97f
////========================================================================
//`define HCODEC_DBLK_RST                8'h50
//`define HCODEC_DBLK_CTRL               8'h51
//`define HCODEC_DBLK_MB_WID_HEIGHT      8'h52
//`define HCODEC_DBLK_STATUS             8'h53
//`define HCODEC_DBLK_CMD_CTRL           8'h54
//`define HCODEC_DBLK_MB_XY              8'h55
//`define HCODEC_DBLK_QP                 8'h56
//`define HCODEC_DBLK_Y_BHFILT           8'h57
//`define HCODEC_DBLK_Y_BHFILT_HIGH      8'h58
//`define HCODEC_DBLK_Y_BVFILT           8'h59
//`define HCODEC_DBLK_CB_BFILT           8'h5a
//`define HCODEC_DBLK_CR_BFILT           8'h5b
//`define HCODEC_DBLK_Y_HFILT            8'h5c
//`define HCODEC_DBLK_Y_HFILT_HIGH       8'h5d
//`define HCODEC_DBLK_Y_VFILT            8'h5e
//`define HCODEC_DBLK_CB_FILT            8'h5f
//`define HCODEC_DBLK_CR_FILT            8'h60
//`define HCODEC_DBLK_BETAX_QP_SEL       8'h61
//`define HCODEC_DBLK_CLIP_CTRL0         8'h62
//`define HCODEC_DBLK_CLIP_CTRL1         8'h63
//`define HCODEC_DBLK_CLIP_CTRL2         8'h64
//`define HCODEC_DBLK_CLIP_CTRL3         8'h65
//`define HCODEC_DBLK_CLIP_CTRL4         8'h66
//`define HCODEC_DBLK_CLIP_CTRL5         8'h67
//`define HCODEC_DBLK_CLIP_CTRL6         8'h68
//`define HCODEC_DBLK_CLIP_CTRL7         8'h69
//`define HCODEC_DBLK_CLIP_CTRL8         8'h6a
//
//`define HCODEC_DBLK_STATUS1            8'h6b
//`define HCODEC_DBLK_GCLK_FREE          8'h6c
//`define HCODEC_DBLK_GCLK_OFF           8'h6d
//
//`define HCODEC_DBLK_AVSFLAGS           8'h6e
//
//// bit 15:0
//`define HCODEC_DBLK_CBPY               8'h70
//// bit 11:8 -- deblk_cbpy_bottom
//// bit 7:4 -- deblk_cbpy_left
//// bit 3:0 -- deblk_cbpy_top
//`define HCODEC_DBLK_CBPY_ADJ           8'h71
//// bit 7:0 -- deblk_cbpc
//`define HCODEC_DBLK_CBPC               8'h72
//// bit 15 -- bottom_mb
//// bit 14 -- left_mb
//// bit 13 -- top_mb
//// bit 12 -- reserved
//// bit 11:8 -- deblk_cbpc_bottom
//// bit 7:4 -- deblk_cbpc_left
//// bit 3:0 -- deblk_cbpc_top
//`define HCODEC_DBLK_CBPC_ADJ           8'h73
//// bit 15:8 -- deblk_hmvd   -- {left_1, left_0, below_1, below_0, block3-0}
//// bit 7:0 -- deblk_vmvd    -- {top_1, top_0, below_1, below_0, block3-0}
//`define HCODEC_DBLK_VHMVD              8'h74
//// bit 13:12 -- right_vmvd
//// bit 11 -- right_above_vmvd
//// bit 10 -- left_below_hmvd
//// bit 9 -- disable_dblk_luma
//// bit 8 -- disable_dblk_chroma
//// bit 7 -- bBelowRefDiff
//// bit 6 -- bLeftRefDiff
//// bit 5 -- bAboveRefDiff
//// bit 4 -- reserved
//// bit 3 -- s_below
//// bit 2 -- s_left
//// bit 1 -- s_above
//// bit 0 -- s
//`define HCODEC_DBLK_STRONG             8'h75
//// bit 14:10 -- PQUANT
//// bit 9:5 -- left_PQUANT
//// bit 4:0 -- top_PQUANT
//`define HCODEC_DBLK_RV8_QUANT          8'h76
//
//`define HCODEC_DBLK_CBUS_HCMD2         8'h77
//`define HCODEC_DBLK_CBUS_HCMD1         8'h78
//`define HCODEC_DBLK_CBUS_HCMD0         8'h79
//`define HCODEC_DBLK_VLD_HCMD2          8'h7a
//`define HCODEC_DBLK_VLD_HCMD1          8'h7b
//`define HCODEC_DBLK_VLD_HCMD0          8'h7c
//
//`define HCODEC_DBLK_OST_YBASE          8'h7d
//`define HCODEC_DBLK_OST_CBCRDIFF       8'h7e
//
////13:8 dblk thread ID and token
////5:0  dblk prearbiter burst num
//`define HCODEC_DBLK_CTRL1              8'h7f
//
////DBLK last address 12'h97f
//
// Closing file:  hcodec_mdec_regs.h
//
//------------------------------------------------------------------------------
// HCODEC VLD module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hcodec_vld_regs.h
//
//========================================================================
//  VLD module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_VLD_CBUS_BASE = 0x0c
// -----------------------------------------------
//
//`define HCODEC_VLD_STATUS_CTRL     8'h00
////
//// bit 10 -- use_old_shift_en
//// bit 9 -- output_mv_not_pmv
//// bit 8:5 -- force_zigzag
//// bit 4 -- force_zigzag_en
//// bit 3 -- disable_viff_anempty_int
//// bit 2 -- disable_m2_ac_coeff_one_cycle
//// bit 1 -- forced_reset  force reset pmv
//// bit 0 -- mpeg_type  0:mpeg1 1: mpeg2
//`define HCODEC_MPEG1_2_REG         8'h01
//`define HCODEC_F_CODE_REG          8'h02
//`define HCODEC_PIC_HEAD_INFO       8'h03
//`define HCODEC_SLICE_VER_POS_PIC_TYPE  8'h04
//`define HCODEC_QP_VALUE_REG        8'h05
//`define HCODEC_MBA_INC             8'h06
//`define HCODEC_MB_MOTION_MODE      8'h07
////`define HCODEC_PACKET_BYTE_COUNT   8'h08
//// bit 15 -- force_search_startcode_en
//// bit 14 -- int_cpu_when_error (before do anything)
//// bit 13 -- vld_error_reset
//// bit 12 -- return_on_slice_header
//// bit 6 -- jpeg_ff00_en
//// bit 5:0 -- vld_power_ctl
//`define HCODEC_POWER_CTL_VLD       8'h08
//
//`define HCODEC_MB_WIDTH	    8'h09
//`define HCODEC_SLICE_QP            8'h0a
//// `define HCODEC_MB_X_MB_Y           8'h0b   // current MBX and MBY
//`define HCODEC_PRE_START_CODE      8'h0b  // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define HCODEC_SLICE_START_BYTE_01 8'h0c  // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define HCODEC_SLICE_START_BYTE_23 8'h0d  // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define HCODEC_RESYNC_MARKER_LENGTH 8'h0e  // Does this exist in HW ? used in $ucode/mpeg4
//
//// bit[6:5] - frame/field info, 01 - top, 10 - bottom, 11 - frame
//// bit[4:0] - buffer ID
//// L0_BUFF_ID_0, L0_BUFF_ID_1, L1_BUFF_ID_0, L1_BUFF_ID_1
//`define HCODEC_DECODER_BUFFER_INFO  8'h0f  // Current Only Used for VC1 Interlace Field
//
//`define HCODEC_FST_FOR_MV_X        8'h10
//`define HCODEC_FST_FOR_MV_Y        8'h11
//`define HCODEC_SCD_FOR_MV_X        8'h12
//`define HCODEC_SCD_FOR_MV_Y        8'h13
//`define HCODEC_FST_BAK_MV_X        8'h14
//`define HCODEC_FST_BAK_MV_Y        8'h15
//`define HCODEC_SCD_BAK_MV_X        8'h16
//`define HCODEC_SCD_BAK_MV_Y        8'h17
//
//// Bit 7:4 -- read_buffer_interlace  0-progressive, 1-interlace, used in VC1
//// bit 3 -- reserved
//// bit 2 -- weighting_prediction
//// bit 1 -- mb_weighting_flag
//// bit 0 -- slice_weighting_flag
//`define HCODEC_VLD_DECODE_CONTROL  8'h18
//`define HCODEC_VLD_RESERVED_19     8'h19
//
//`define HCODEC_VIFF_BIT_CNT        8'h1a
//`define HCODEC_BYTE_ALIGN_PEAK_HI  8'h1b
//`define HCODEC_BYTE_ALIGN_PEAK_LO  8'h1c
//`define HCODEC_NEXT_ALIGN_PEAK     8'h1d  // Does this exist in HW ? used in $ucode/mpeg4
//
//// bit 19    : vc1_inv_intra_co_mb_ref_rd
//// bit 18    : vc1_inv_co_mb_ref_rd
//// bit 17    : vc1_inv_intra_co_mb_ref_wr
//// bit 16    : vc1_inv_co_mb_ref_wr
//// bit 15    : reserved
//// bit 14    : avs_drop_enable
//// bit 13:12 : avs_drop_ptr
//// bit 11:8  : avs_demu_ctl_reg
//// bit 7 : avs_enable
//// bit 6 : disable_dblk_hcmd
//// bit 5 : disable_mc_hcmd
//// bit 4 : first_mode3_set enable
//// bit 3 : first_mode3
//// bit 2:1 : vc1_profile  0-SP, 1-MP, 2-reserved, 3-AP
//// bit 0   : vc1_enable
//`define HCODEC_VC1_CONTROL_REG     8'h1e
//
//`define HCODEC_PMV1_X              8'h20
//`define HCODEC_PMV1_Y              8'h21
//`define HCODEC_PMV2_X              8'h22
//`define HCODEC_PMV2_Y              8'h23
//`define HCODEC_PMV3_X              8'h24
//`define HCODEC_PMV3_Y              8'h25
//`define HCODEC_PMV4_X              8'h26
//`define HCODEC_PMV4_Y              8'h27
//// Can't use the same address for different defines
//// Therefore, create a single define HCODEC_that covers both
//// Only appears to be used in micro-code since the VLD hardware is
//// hard coded.
//// `define HCODEC_M4_TABLE_SELECT     8'h28  // Does this exist in HW ? Added from register_mp2.h
//// `define HCODEC_M4_TABLE_OUTPUT     8'h28  // Does this exist in HW ? Added from register_mp2.h
//`define HCODEC_M4_TABLE_SELECT     8'h28
//`define HCODEC_M4_CONTROL_REG      8'h29
//`define HCODEC_BLOCK_NUM           8'h2a  // Does this exist in HW ? Added from register_mp2.h
//`define HCODEC_PATTERN_CODE        8'h2b  // Does this exist in HW ? Added from register_mp2.h
//`define HCODEC_MB_INFO             8'h2c  // Does this exist in HW ? Added from register_mp2.h
//`define HCODEC_VLD_DC_PRED         8'h2d  // Does this exist in HW ? Added from register_mp4.h
//`define HCODEC_VLD_ERROR_MASK      8'h2e
//`define HCODEC_VLD_DC_PRED_C       8'h2f  // Does this exist in HW ? Added from register_mp4.h
//
//`define HCODEC_LAST_SLICE_MV_ADDR  8'h30
//`define HCODEC_LAST_MVX            8'h31
//`define HCODEC_LAST_MVY            8'h32
//
//`define HCODEC_VLD_C38             8'h38
//`define HCODEC_VLD_C39             8'h39
//
//`define HCODEC_VLD_STATUS          8'h3a  // Does this exist in HW ? used in $ucode/real/amrisc/rv.s
//`define HCODEC_VLD_SHIFT_STATUS    8'h3b  // Does this exist in HW ? used in $ucode/real/amrisc/rv.s
//// `define HCODEC_VLD_SHIFT_INFO      8'h3b  // Does this exist in HW ? used in $ucode/mpeg4
//`define HCODEC_VOFF_STATUS         8'h3c  // Does this exist in HW ? used in $ucode/mpeg4
//
//`define HCODEC_VLD_C3D             8'h3d
//
//`define HCODEC_VLD_DBG_INDEX       8'h3e
//
//
//// vld_buff_info -- (index == 0)
//// Bit[7:6]  mv_UR_ready_cnt;
//// Bit[5]  vld_wr_idx
//// Bit[4]  iq_rd_idx
//// Bit[3]  vld_vi_block_rdy_1
//// Bit[2]  vld_vi_block_rdy_2
//// Bit[1]  voff_empty_1
//// Bit[0]  voff_empty_2
//
//// cabac_buff_info_0 -- (index == 1)
//// Bit[31] shift_data_ready
//// Bit[30:29] Reserved
//// Bit[28:24] cabac_buffer_ptr
//// Bit[23:0] cabac_buffer
//
//// cabac_buff_info_1 -- (index == 2)
//// Bit[31:29] Reserved
//// Bit[28:20] Drange
//// Bit[19:16] bin_count_4
//// Bit[15:13] Reserved
//// Bit[12:6] context_mem_do
//// Bit[5:3] coeff_state
//// Bit[2:0] mvd_state
//
//// h264_mv_present -- (index == 3)
//// Bit[31:16] mv_present_l0
//// Bit[15:0] mv_present_l1
//
//// h264_mv_cal_info_0 -- (index == 4)
//// [31:28] mv_cal_state
//// [27:24] direct_spatial_cnt
//// Bit[23:21] Reserved
//// Bit[20] mv_UR_ready_for_mv_cal
//// Bit[19] co_mb_mem_ready_for_mv_cal
//// Bit[18] mc_dblk_cmd_if_busy
//// Bit[17] h264_co_mb_wr_busy
//// Bit[16] H264_cbp_blk_ready
//// Bit[15] mc_hcmd_rrdy
//// Bit[14] mc_hcmd_srdy
//// Bit[13] mc_cmd_if_ready
//// Bit[12] mc_hcmd_mv_available
//// Bit[11:8] mc_cmd_if_state
//// Bit[7] dblk_hcmd_rrdy
//// Bit[6] dblk_hcmd_srdy
//// Bit[5] dblk_cmd_if_ready
//// Bit[4] dblk_hcmd_mv_available
//// Bit[3:0] dblk_cmd_if_state
//
//// h264_mv_cal_info_1 -- (index == 5)
////  Bit[31:29] Reserved
////  Bit[28:24] total_mvd_num_l0
////  Bit[23:21] Reserved
////  Bit[20:16] mv_cal_ptr_l0
////  Bit[15:13] Reserved
////  Bit[12:8] mc_hcmd_ptr_l0
////  Bit[7:5] Reserved
////  Bit[4:0] dblk_hcmd_ptr_l0
//
//// h264_mv_cal_info_2 -- (index == 6)
////  Bit[31:29] Reserved
////  Bit[28:24] total_mvd_num_l1
////  Bit[23:21] Reserved
////  Bit[20:16] mv_cal_ptr_l1
////  Bit[15:13] Reserved
////  Bit[12:8] mc_hcmd_ptr_l1
////  Bit[7:5] Reserved
////  Bit[4:0] dblk_hcmd_ptr_l1
//
//// h264_co_mb_info -- (index == 7)
//// Bit[31:26] Reserved
//// Bit[25] mv_scale_cal_busy
//// Bit[24:20] co_mv_count
//// Bit[19:16] co_mv_process_state
//// Bit[15] h264_co_mb_rd_busy
//// Bit[15] h264_co_mb_rd_ready
//// Bit[13:12] co_mv_transfer_block_cnt
//// Bit[11:8] co_mv_transfer_ptr
//// Bit[7] co_mv_POC_l1_busy
//// Bit[6] h264_weight_scale_cal_en
//// Bit[5] weight_cal_busy
//// Bit[4] weight_cal_not_finished
//// Bit[3:0] weight_process_state
//
//`define HCODEC_VLD_DBG_DATA        8'h3f
//// --------------------------------------------
//// VIFIFO DDR Interface
//// --------------------------------------------
//// The VIFIFO start pointer into DDR memory is a 32-bit number
//// The Start pointer will automatically be truncated to land on
//// an 8-byte boundary.  That is, bits [2:0] = 0;
//`define HCODEC_VLD_MEM_VIFIFO_START_PTR        8'h40
//// The current pointer points so some location between the START and END
//// pointers.  The current pointer is a BYTE pointer.  That is, you can
//// point to any BYTE address within the START/END range
//`define HCODEC_VLD_MEM_VIFIFO_CURR_PTR         8'h41
//`define HCODEC_VLD_MEM_VIFIFO_END_PTR          8'h42
//`define HCODEC_VLD_MEM_VIFIFO_BYTES_AVAIL      8'h43
//// VIFIFO FIFO Control
//// bit  [31:24] viff_empty_int_enable_cpu[7:0]
//// bit  [23:16] viff_empty_int_enable_amrisc[7:0]
////   -bit 23 Video BUFFER < 0x400 Bytes
////   -bit 22 Video BUFFER < 0x200 Bytes
////   -bit 21 Video BUFFER < 0x100 Bytes
////   -bit 20 Video BUFFER < 0x80 Bytes
////   -bit 19 Video BUFFER < 0x40 Bytes
////   -bit 18 Video BUFFER < 0x20 Bytes
////   -bit 17 vififo  < 16 double words
////   -bit 16 vififo  < 8 double words
//// bit  [15:13] unused
//// bit  [12]    A_urgent
//// bit  [11]    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request
//// bit  [10]    use_level       Set this bit to 1 to enable filling of the FIFO controlled by the buffer
////                              level control.  If this bit is 0, then use bit[1] to control the enabling of filling
//// bit  [9]     Data Ready.     This bit is set when data can be popped
//// bit  [8]     fill busy       This bit will be high when we're fetching data from the DDR memory
////                              To reset this module, set cntl_enable = 0, and then wait for busy = 0.
////                              After that you can pulse cntl_init to start over
//// bit  [7]     init_with_cntl_init
//// bit  [6]     reserved
//// bits [5:3]   endian:         see $lib/rtl/ddr_endian.v
//// bit  [2]     cntl_empty_en   Set to 1 to enable reading the DDR memory FIFO
////                              Set cntl_empty_en = cntl_fill_en = 0 when pulsing cntl_init
//// bit  [1]     cntl_fill_en    Set to 1 to enable reading data from DDR memory
//// bit  [0]     cntl_init:      After setting the read pointers, sizes, channel masks
////                              and read masks, set this bit to 1 and then to 0
////                              NOTE:  You don't need to pulse cntl_init if only the start address is
////                              being changed
//`define HCODEC_VLD_MEM_VIFIFO_CONTROL         8'h44
//// --------------------------------------------
//// VIFIFO Buffer Level Manager
//// --------------------------------------------
//`define HCODEC_VLD_MEM_VIFIFO_WP              8'h45 // Manual or Parser write pointer
//`define HCODEC_VLD_MEM_VIFIFO_RP              8'h46
//`define HCODEC_VLD_MEM_VIFIFO_LEVEL           8'h47 // must be low first to shadow low/high 16-bit words
////
//// bit  [8]     use_parser_video2_wp
//// bit  [7]     vbuf2_out_manual
//// bit  [6]     vbuf_out_manual
//// bit  [5]     empty (ReadOnly)
//// bit  [4]     full (ReadOnly)
//// bit  [3:2]   reserved
//// bit  [1]     manual mode     Set to 1 for manual write pointer mode
//// bit  [0]     Init            Set high then low after everything has been initialized
//`define HCODEC_VLD_MEM_VIFIFO_BUF_CNTL        8'h48
//
//// bit 31:16 -- drop_bytes
//// bit 15:14 -- drop_status (Read-Only)
//// bit 13:12 -- sync_match_position (Read-Only)
//// bit 11:6 -- reserved
//// bit 5:4 -- TIME_STAMP_NUMBER, 0-32bits, 1-64bits, 2-96bits, 3-128bits
//// bit 3 -- stamp_soft_reset
//// bit 2 -- TIME_STAMP_length_enable
//// bit 1 -- TIME_STAMP_sync64_enable
//// bit 0 -- TIME_STAMP_enable
//`define HCODEC_VLD_TIME_STAMP_CNTL            8'h49
//// bit 31:0 -- TIME_STAMP_SYNC_CODE_0
//`define HCODEC_VLD_TIME_STAMP_SYNC_0          8'h4a
//// bit 31:0 -- TIME_STAMP_SYNC_CODE_1
//`define HCODEC_VLD_TIME_STAMP_SYNC_1          8'h4b
//// bit 31:0 TIME_STAMP_0
//`define HCODEC_VLD_TIME_STAMP_0               8'h4c
//// bit 31:0 TIME_STAMP_1
//`define HCODEC_VLD_TIME_STAMP_1               8'h4d
//// bit 31:0 TIME_STAMP_2
//`define HCODEC_VLD_TIME_STAMP_2               8'h4e
//// bit 31:0 TIME_STAMP_3
//`define HCODEC_VLD_TIME_STAMP_3               8'h4f
//// bit 31:0 TIME_STAMP_LENGTH
//`define HCODEC_VLD_TIME_STAMP_LENGTH          8'h50
//
//// bit 15:0 vififo_rd_count
//`define HCODEC_VLD_MEM_VIFIFO_WRAP_COUNT      8'h51
//
//// bit 29:24 A_brst_num
//// bit 21:16 A_id
//// bit 15:0 level_hold
//`define HCODEC_VLD_MEM_VIFIFO_MEM_CTL         8'h52
//
//`define HCODEC_VLD_MEM_VBUF_RD_PTR            8'h53 // manual read address for VBUF1
//`define HCODEC_VLD_MEM_VBUF2_RD_PTR           8'h54 // manual read address for VBUF2
//
//`define HCODEC_VLD_MEM_SWAP_ADDR              8'h55
//// bit[23:16] - swap_d_count (Read Only)
//// bit[15:8]  - swap_a_count (Read Only)
//// bit [7] - swap busy (Read Only)
//// bit [6:2] - reserved
//// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
//// bit [0] - swap active
//`define HCODEC_VLD_MEM_SWAP_CTL               8'h56
//
// Closing file:  hcodec_vld_regs.h
//
//------------------------------------------------------------------------------
// HCODEC IQIDCT module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hcodec_iqidct_regs.h
//
//========================================================================
//  IQ/IDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_IQIDCT_CBUS_BASE = 0x0e
// -----------------------------------------------
//
//`define HCODEC_VCOP_CTRL_REG       8'h00
//`define HCODEC_QP_CTRL_REG         8'h01
//`define HCODEC_INTRA_QUANT_MATRIX  8'h02
//`define HCODEC_NON_I_QUANT_MATRIX  8'h03
//`define HCODEC_DC_SCALER           8'h04
//`define HCODEC_DC_AC_CTRL          8'h05
//// `define HCODEC_RV_AI_CTRL          8'h05  // ONLY for $ucode/real/amrisc/rv.s reg value from apollo
//`define HCODEC_DC_AC_SCALE_MUL     8'h06
//`define HCODEC_DC_AC_SCALE_DIV     8'h07
//// `define HCODEC_DC_AC_SCALE_RESULT  8'h06
//// `define HCODEC_RESERVED_E07        8'h07
//`define HCODEC_POWER_CTL_IQIDCT    8'h08
//`define HCODEC_RV_AI_Y_X           8'h09
//`define HCODEC_RV_AI_U_X           8'h0a
//`define HCODEC_RV_AI_V_X           8'h0b
//// bit 15:0 will count up when rv_ai_mb finished when non zero
//// and rv_ai_mb_finished_int will be generate when this is not zero
//`define HCODEC_RV_AI_MB_COUNT      8'h0c
//// For H264 I in PB picture Use -- dma type : h264_next_intra_dma
//`define HCODEC_NEXT_INTRA_DMA_ADDRESS 8'h0d
//// Bit 0 -- constrained_intra_pred_flag for H264
//`define HCODEC_IQIDCT_CONTROL         8'h0e
//
//
//// Bit[31:19] Reserved
//// Bit[18] iq_waiting
//// Bit[17] iq_om_wr_idx
//// Bit[16] iq_om_rd_idx
//// Bit[15] iq_om_busy
//// Bit[14] iq_om_2_busy
//// Bit[13] idx_fifo_0
//// Bit[12] idx_fifo_1
//// Bit[11] idx_fifo_2
//// Bit[10] idx_fifo_3
//// Bit[9] idx_fifo_4
//// Bit[8] idx_fifo_5
//// Bit[7] idx_fifo_6
//// Bit[6] idx_fifo_7
//// Bit[5:3] idx_fifo_wp
//// Bit[2:0] idx_fifo_rp
//
//`define HCODEC_IQIDCT_DEBUG_INFO_0    8'h0f
//
//// For RTL Simulation Only
//`define HCODEC_DEBLK_CMD              8'h10
//
//// Bit[15+16] ds_mc_valid_2
//// Bit[14+16] new_idct1_rd_idx_2
//// Bit[13+16] new_idct1_wr_idx_2
//// Bit[12+16] idct1_buff0_busy_2
//// Bit[11+16] idct1_buff1_busy_2
//// Bit[10+16] new_idct1_busy_2
//// Bit[9+16] iq_om_8val_2
//// Bit[8+16] idct1_pipe_busy_2
//
//// Bit[7+16] wait_mb_left_finish_hold_2
//// Bit[6+16] new_idct2_rd_idx_2
//// Bit[5+16] new_idct2_wr_idx_2
//// Bit[4+16] idct2_buff0_busy_2
//// Bit[3+16] idct2_buff1_busy_2
//// Bit[2+16] idct2_en_2
//// Bit[1+16] new_idct2_busy_2
//// Bit[0+16] new_idct1_ready_2
//
//// Bit[15] ds_mc_valid_1
//// Bit[14] new_idct1_rd_idx_1
//// Bit[13] new_idct1_wr_idx_1
//// Bit[12] idct1_buff0_busy_1
//// Bit[11] idct1_buff1_busy_1
//// Bit[10] new_idct1_busy_1
//// Bit[9] iq_om_8val_1
//// Bit[8] idct1_pipe_busy_1
//
//// Bit[7] wait_mb_left_finish_hold_1
//// Bit[6] new_idct2_rd_idx_1
//// Bit[5] new_idct2_wr_idx_1
//// Bit[4] idct2_buff0_busy_1
//// Bit[3] idct2_buff1_busy_1
//// Bit[2] idct2_en_1
//// Bit[1] new_idct2_busy_1
//// Bit[0] new_idct1_ready_1
//
//`define HCODEC_IQIDCT_DEBUG_IDCT      8'h11
//
//
//
//// bit 31 -- convas_enable
//// bit 30:24 -- convas_x_count ( 8 pixels / 64 bits )
//// bit 23:16 -- convas_y_count
//// bit 15   -- dcac_dma_busy
//// bit 14   -- dcac_dma_urgent
//// bit 13:8 -- dcac_dma_count
//// bit 7    -- dcac_dma_rw
//// bit 6    -- dcac_skip_read_mode
//// bit 5:0  -- dcac_dma_offset
//`define HCODEC_DCAC_DMA_CTRL        8'h12
//// when (convas_enable == 0 )
////   bit 31:0 dcac_dma_addr
//// when (convas_enable == 1 )
////   bit 31:25 canvas_addr (7 bits)
////   bit 24:12 convas_y_start ( 13 btis )
////   bit 11:0  convas_x_start ( 12 btis )
//`define HCODEC_DCAC_DMA_ADDRESS     8'h13
//// bit 7:0 -- dcac_cpu_addr
//`define HCODEC_DCAC_CPU_ADDRESS     8'h14
//// bit 31:0 -- dcac_cpu_data
//`define HCODEC_DCAC_CPU_DATA        8'h15
//
//// bit 31:19 -- reserved
//// bit 18:16 -- block_num_reg -- Read-Only
//// bit 15:0 -- dcac_mb_count
//`define HCODEC_DCAC_MB_COUNT        8'h16
//
//// bit 31:18 -- reserved
//// For H264 :
////   bit 17:2 -- h264_quant
////   bit 11:6 -- h264_quant_c
////   bit  5:0 -- h264_quant_c
//// For VC1 :
////   bit    17 -- qindex_GT_8
////   bit    16 -- HalfQPStep
////   bit 15:12 -- eQuantMode
////   bit 11:6  -- AltPQuant
////   bit  5:0  -- PQuant
////
//`define HCODEC_IQ_QUANT             8'h17
//
//// bit 31:24  -- bitplane_width
//// bit 23:16  -- bitplane_height
//// bit 15:14  -- bitplane_start_x
//// bit 13:12  -- bitplane_start_y
//// bit 11:4   -- reserved
//// bit 3:1    -- bitplane_type
//// bit 0      -- bitplane_busy
//`define HCODEC_VC1_BITPLANE_CTL     8'h18
//
//
//
//    `define HCODEC_RAM_TEST_CMD        12'h002
//    `define HCODEC_RAM_TEST_ADDR       12'h003
//    `define HCODEC_RAM_TEST_DATAH      12'h004
//    `define HCODEC_RAM_TEST_DATAL      12'h005
//
//    `define HCODEC_RAM_TEST_RD_CMD	    16'h0000
//    `define HCODEC_RAM_TEST_WR_CMD	    16'h8000
//    `define HCODEC_IDCT_TM2_PT0	    16'h0001
//    `define HCODEC_IDCT_TM2_PT1	    16'h0002
//    `define HCODEC_IDCT_TM1_PT0	    16'h0004
//    `define HCODEC_IDCT_TM1_PT1	    16'h0008
//    `define HCODEC_IQ_OMEM_PT0	        16'h0010
//    `define HCODEC_IQ_OMEM_PT1	        16'h0020
//    `define HCODEC_MC_IMEM_PT0	        16'h0040
//    `define HCODEC_ALL_RAM_PTS	        16'h007f
//
////======================================
////  VCOP Control Register Bits
////
////======================================
//    //`define HCODEC_IQIDCT_RESET	    16'h0001	    // Bit 0
//    `define HCODEC_QM_WEN		    16'h0002	    // Bit 1
//    `define HCODEC_IQIDCT_ENABLE	    16'h0004	    // Bit 2
//    `define HCODEC_INTRA_QM	    16'h0008	    // Bit 3	0 = Use default; 1 = use loaded
//    `define HCODEC_NINTRA_QM	    16'h0010	    // Bit 4	0 = Use default; 1 = use loaded
//
////======================================
////  QP Control Register Bits
////
////======================================
//    `define HCODEC_INTRA_MODE	    16'h0080	    // Bit 7
//// Duplicate Address:  When actually used
//// please move to a different address
//// `define HCODEC_FLD_DCT_TYPE	    16'h0100	    // Bit 8	0 = Frame DCT; 1 = field DCT
//
//
// Closing file:  hcodec_iqidct_regs.h
//
//------------------------------------------------------------------------------
// HCODEC IQIDCT module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hcodec_vcpu_regs.h
//
//========================================================================
//  VCPU module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_VCPU_CBUS_BASE = 0x03
// -----------------------------------------------
//`define HCODEC_MSP                 8'h00
//`define HCODEC_MPSR                8'h01
//`define HCODEC_MINT_VEC_BASE       8'h02
//`define HCODEC_MCPU_INTR_GRP       8'h03
//`define HCODEC_MCPU_INTR_MSK       8'h04
//`define HCODEC_MCPU_INTR_REQ       8'h05
//`define HCODEC_MPC_P               8'h06
//`define HCODEC_MPC_D               8'h07
//`define HCODEC_MPC_E			    8'h08
//`define HCODEC_MPC_W			    8'h09
//`define HCODEC_MINDEX0_REG			8'h0a
//`define HCODEC_MINDEX1_REG			8'h0b
//`define HCODEC_MINDEX2_REG			8'h0c
//`define HCODEC_MINDEX3_REG			8'h0d
//`define HCODEC_MINDEX4_REG			8'h0e
//`define HCODEC_MINDEX5_REG			8'h0f
//`define HCODEC_MINDEX6_REG			8'h10
//`define HCODEC_MINDEX7_REG			8'h11
//`define HCODEC_MMIN_REG			8'h12
//`define HCODEC_MMAX_REG			8'h13
//`define HCODEC_MBREAK0_REG			8'h14
//`define HCODEC_MBREAK1_REG			8'h15
//`define HCODEC_MBREAK2_REG			8'h16
//`define HCODEC_MBREAK3_REG			8'h17
//`define HCODEC_MBREAK_TYPE			8'h18
//`define HCODEC_MBREAK_CTRL			8'h19
//`define HCODEC_MBREAK_STAUTS		8'h1a
//`define HCODEC_MDB_ADDR_REG		8'h1b
//`define HCODEC_MDB_DATA_REG		8'h1c
//`define HCODEC_MDB_CTRL			8'h1d
//`define HCODEC_MSFTINT0            8'h1e
//`define HCODEC_MSFTINT1            8'h1f
//
//`define HCODEC_CSP                 8'h20
//`define HCODEC_CPSR                8'h21
//`define HCODEC_CINT_VEC_BASE       8'h22
//`define HCODEC_CCPU_INTR_GRP       8'h23
//`define HCODEC_CCPU_INTR_MSK       8'h24
//`define HCODEC_CCPU_INTR_REQ       8'h25
//`define HCODEC_CPC_P               8'h26
//`define HCODEC_CPC_D               8'h27
//`define HCODEC_CPC_E			    8'h28
//`define HCODEC_CPC_W			    8'h29
//`define HCODEC_CINDEX0_REG			8'h2a
//`define HCODEC_CINDEX1_REG			8'h2b
//`define HCODEC_CINDEX2_REG			8'h2c
//`define HCODEC_CINDEX3_REG			8'h2d
//`define HCODEC_CINDEX4_REG			8'h2e
//`define HCODEC_CINDEX5_REG			8'h2f
//`define HCODEC_CINDEX6_REG			8'h30
//`define HCODEC_CINDEX7_REG			8'h31
//`define HCODEC_CMIN_REG			8'h32
//`define HCODEC_CMAX_REG			8'h33
//`define HCODEC_CBREAK0_REG			8'h34
//`define HCODEC_CBREAK1_REG			8'h35
//`define HCODEC_CBREAK2_REG			8'h36
//`define HCODEC_CBREAK3_REG			8'h37
//`define HCODEC_CBREAK_TYPE			8'h38
//`define HCODEC_CBREAK_CTRL			8'h39
//`define HCODEC_CBREAK_STAUTS		8'h3a
//`define HCODEC_CDB_ADDR_REG		8'h3b
//`define HCODEC_CDB_DATA_REG		8'h3c
//`define HCODEC_CDB_CTRL			8'h3d
//`define HCODEC_CSFTINT0            8'h3e
//`define HCODEC_CSFTINT1            8'h3f
//
//`define HCODEC_IMEM_DMA_CTRL       8'h40
//`define HCODEC_IMEM_DMA_ADR        8'h41
//`define HCODEC_IMEM_DMA_COUNT      8'h42
//// bit[29:24] A_brst_num_imem
//// bit[21:16] A_id_imem
//// bit[11:0] wrrsp_count_imem (reserved)
//`define HCODEC_WRRSP_IMEM          8'h43
//
//`define HCODEC_LMEM_DMA_CTRL       8'h50
//`define HCODEC_LMEM_DMA_ADR        8'h51
//`define HCODEC_LMEM_DMA_COUNT      8'h52
//// bit[29:24] A_brst_num_lmem
//// bit[21:16] A_id_lmem
//// bit[11:0] wrrsp_count_lmem
//`define HCODEC_WRRSP_LMEM          8'h53
//
//`define HCODEC_MAC_CTRL1			8'h60
//`define HCODEC_ACC0REG1			8'h61
//`define HCODEC_ACC1REG1			8'h62
//
//`define HCODEC_MAC_CTRL2			8'h70
//`define HCODEC_ACC0REG2			8'h71
//`define HCODEC_ACC1REG2			8'h72
//`define HCODEC_CPU_TRACE			8'h80
//
//
// Closing file:  hcodec_vcpu_regs.h
//
//------------------------------------------------------------------------------
// HEVC_ASSIST module level register offset
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_ASSIST_CBUS_BASE = 0x00
// -----------------------------------------------
#define HEVC_ASSIST_AFIFO_CTRL                     ((0x2001  << 2) + 0xfe320000)
#define HEVC_ASSIST_AFIFO_CTRL1                    ((0x2002  << 2) + 0xfe320000)
#define HEVC_ASSIST_GCLK_EN                        ((0x2003  << 2) + 0xfe320000)
#define HEVC_ASSIST_SW_RESET                       ((0x2004  << 2) + 0xfe320000)
#define HEVC_ASSIST_AFIFO_CTRL2                    ((0x2005  << 2) + 0xfe320000)
// bit[31:28] - hed_wr_id (Write Only)
// bit[31:16] - hed_fb_wr_total_page_num (Read Only)
// bit[15:12] - hed_wr_map_addr_id
// bit[11]    - hed_wr_flush
// bit[10:8]  - hed_wr_map_addr_endian
// bit[7]     - hed_wr_map_addr_active(Read Only)
// bit[6:2]   - wr_entry_pending_num(Read Only)
// bit[1]     - hed_fb_wr_addr_auto_rd
// bit[0]     - hed_fb_wr_en
#define HEVC_ASSIST_HED_FB_W_CTL                   ((0x2006  << 2) + 0xfe320000)
// bit[31:28] - hed_rd_id (Write Only)
// bit[27:16] - hed_rd_map_auto_halt_num (Write Only)
// bit[31:16] - hed_fb_rd_total_page_num (Read Only)
// bit[15:12] - hed_rd_map_addr_id
// bit[11]    - hed_rd_map_auto_halt_en
// bit[10:8]  - hed_rd_map_addr_endian
// bit[7]     - hed_rd_map_addr_active(Read Only)
// bit[6:2]   - rd_entry_pending_num
// bit[1]     - hed_fb_rd_addr_auto_rd
// bit[0]     - hed_fb_rd_en
#define HEVC_ASSIST_HED_FB_R_CTL                   ((0x2007  << 2) + 0xfe320000)
// WRITE
// bit[31] - heb_fb_page_addr_target 0-wr_addr, 1-rd_addr
// bit[30:20] - Reserved
// bit[19:0] - heb_fb_page_addr (4k page)
// READ:
// bit[31]   - srdy_hed_fb_wr_addr
// bit[30]   - rrdy_hed_fb_wr_addr
// bit[29]   - srdy_hed_fb_rd_addr
// bit[28]   - rrdy_hed_fb_rd_addr
// bit[27]   - hed_fb_read_halt
// bit[26]   - hed_wrrsp_count[7]
// bit[25:21] - fb_rd_status
// bit[20] -    EOS_sent
// bit[19:16] - EOS_cnt
// bit[15:14] - hed_fb_write_status
// bit[13:7] - hed_rdrsp_count
// bit[6:0]  - hed_wrrsp_count
#define HEVC_ASSIST_HED_FB_ADDR                    ((0x2008  << 2) + 0xfe320000)
#define HEVC_ASSIST_MMU_MAP_ADDR                   ((0x2009  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR                ((0x200a  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR               ((0x200b  << 2) + 0xfe320000)
// bit[31:20] -- fb_read_lcu_y // READ only
// bit[19:8]  -- fb_read_lcu_x // READ only
// bit[7]     -- fb_read_lcu_latch
// bit[6:5]   -- reserved
// bit[4]  -- fb_disable_wr_iqit_buf
// bit[3]  -- fb_read_avs2_enable
// bit[2]  -- fb_read_vp9_enable
// bit[1]  -- fb_avs2_enable
// bit[0]  -- fb_vp9_enable
#define HEVC_ASSIST_HED_FB_CTL                     ((0x200c  << 2) + 0xfe320000)
// [31:16] height
// [15:0] width
#define HEVC_ASSIST_PIC_SIZE_FB_READ               ((0x200d  << 2) + 0xfe320000)
#define HEVC_ASSIST_MMU_MAP_ADDR2                  ((0x200e  << 2) + 0xfe320000)
// bit[21:20] ipp_intralbuf_axiaddr_prefix
// bit[19:18] awaddr_axi_dma_prefix
// bit[17:16] araddr_axi_dma_prefix
// bit[15:14] awaddr_axi_stream_prefix
// bit[13:12] araddr_axi_stream_prefix
// bit[11:10] awaddr_axi_fb_prefix
// bit[9:8]   araddr_axi_fb_prefix
// bit[7:6]   vcpu_lmem_dma_prefix
// bit[5:4]   vcpu_imem_dma_prefix
// bit[3:2]   fb_wr_mmu_map_addr_prefix
// bit[1:0]   fb_rd_mmu_map_addr_prefix
#define HEVC_ASSIST_AXIADDR_PREFIX                 ((0x200f  << 2) + 0xfe320000)
// bit[31]- parser_iqit_buff_clk_force_on
// bit[1] - parser_iqit_buff_bypass
// bit[0] - parser_iqit_buff_sw_rst
#define HEVC_PARSER_IQIT_BUFF_CTL                  ((0x2010  << 2) + 0xfe320000)
#define HEVC_PARSER_IQIT_BUFF_STATUS               ((0x2011  << 2) + 0xfe320000)
#define HEVC_ASSIST_MMU_MAP_ADDR_DBE1              ((0x2012  << 2) + 0xfe320000)
#define HEVC_ASSIST_GCLK_EN_DISABLE                ((0x2014  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT0                      ((0x2015  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT1                      ((0x2016  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT2                      ((0x2017  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT3                      ((0x2018  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT4                      ((0x2019  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT5                      ((0x201a  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT6                      ((0x201b  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT7                      ((0x201c  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT8                      ((0x201d  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INT9                      ((0x201e  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTA                      ((0x201f  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTB                      ((0x2020  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTC                      ((0x2021  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTD                      ((0x2022  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTE                      ((0x2023  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR1_INTF                      ((0x2024  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT0                      ((0x2025  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT1                      ((0x2026  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT2                      ((0x2027  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT3                      ((0x2028  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT4                      ((0x2029  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT5                      ((0x202a  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT6                      ((0x202b  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT7                      ((0x202c  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT8                      ((0x202d  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INT9                      ((0x202e  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTA                      ((0x202f  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTB                      ((0x2030  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTC                      ((0x2031  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTD                      ((0x2032  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTE                      ((0x2033  << 2) + 0xfe320000)
#define HEVC_ASSIST_AMR2_INTF                      ((0x2034  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBX_SSEL                       ((0x2035  << 2) + 0xfe320000)
#define HEVC_ASSIST_TIMER0_LO                      ((0x2036  << 2) + 0xfe320000)
#define HEVC_ASSIST_TIMER0_HI                      ((0x2037  << 2) + 0xfe320000)
#define HEVC_ASSIST_TIMER1_LO                      ((0x2038  << 2) + 0xfe320000)
#define HEVC_ASSIST_TIMER1_HI                      ((0x2039  << 2) + 0xfe320000)
#define HEVC_ASSIST_DMA_INT                        ((0x203a  << 2) + 0xfe320000)
#define HEVC_ASSIST_DMA_INT_MSK                    ((0x203b  << 2) + 0xfe320000)
#define HEVC_ASSIST_DMA_INT2                       ((0x203c  << 2) + 0xfe320000)
#define HEVC_ASSIST_DMA_INT_MSK2                   ((0x203d  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX0_IRQ_REG                  ((0x2040  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX0_CLR_REG                  ((0x2041  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX0_MASK                     ((0x2042  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX0_FIQ_SEL                  ((0x2043  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX1_IRQ_REG                  ((0x2044  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX1_CLR_REG                  ((0x2045  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX1_MASK                     ((0x2046  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX1_FIQ_SEL                  ((0x2047  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX2_IRQ_REG                  ((0x2048  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX2_CLR_REG                  ((0x2049  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX2_MASK                     ((0x204a  << 2) + 0xfe320000)
#define HEVC_ASSIST_MBOX2_FIQ_SEL                  ((0x204b  << 2) + 0xfe320000)
// bit[31:24] - read request
// bit[23:16] - write request
// bit[15] - disable_aml_axi_clk_gating_b
// bit[14] - disable_arb_b
// bit[13:12] - Reserved
// bit[11:8] - arb_switch_cnt_b
// bit[7] - disable_aml_axi_clk_gating
// bit[6] - disable_arb
// bit[5] - aw_urgent_out_en
// bit[4] - ar_urgent_out_en
// bit[3:0] - arb_switch_cnt
#define HEVC_ASSIST_AXI_CTRL                       ((0x204c  << 2) + 0xfe320000)
// bit[31:24] - read arb result
// bit[23:16] - write arb result
// bit[15:12] - read_ar_cnt
// bit[11:8] - write_aw_cnt
// bit[7] - arvalid_axi_s0
// bit[6] - arready_axi_s0
// bit[5] - awvalid_axi_s0
// bit[4] - awready_axi_s0
// bit[3:0] - write_fifo_cnt
#define HEVC_ASSIST_AXI_STATUS                     ((0x204d  << 2) + 0xfe320000)
// bit[31:24] - read request b
// bit[23:16] - write request b
// bit[15:0] - Reserved
#define HEVC_ASSIST_AXI_STATUS2_HI                 ((0x204e  << 2) + 0xfe320000)
// bit[31:24] - read arb result b
// bit[23:16] - write arb result b
// bit[15:12] - read_ar_cnt b
// bit[11:8] - write_aw_cnt b
// bit[7] - arvalid_axi_s0 b
// bit[6] - arready_axi_s0 b
// bit[5] - awvalid_axi_s0 b
// bit[4] - awready_axi_s0 b
// bit[3:0] - write_fifo_cnt b
#define HEVC_ASSIST_AXI_STATUS2_LO                 ((0x204f  << 2) + 0xfe320000)
// bit[7:4] - FB read AXI ID
// bit[3:0] - FB write AXI ID, MSB 3 bits
#define HEVC_ASSIST_FB_CTL                         ((0x2050  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_W_CTL                       ((0x2051  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_W_CTL1                      ((0x2052  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_WID                         ((0x2053  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_R_CTL                       ((0x2054  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_R_CTL1                      ((0x2055  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_RID                         ((0x2056  << 2) + 0xfe320000)
#define HEVC_ASSIST_PIC_SIZE_FB_READ1              ((0x2057  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_PIC_CLR                     ((0x2058  << 2) + 0xfe320000)
#define HEVC_ASSIST_BACKCORE_INT_STATUS            ((0x2059  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_TILE_INFO_WPTR              ((0x2060  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_TILE_INFO_RPTR              ((0x2061  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_WR_ADDR0                    ((0x2062  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_WR_ADDR1                    ((0x2063  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_RD_ADDR0                    ((0x2064  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_RD_ADDR1                    ((0x2065  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR0               ((0x2066  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR1               ((0x2067  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR0              ((0x2068  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR1              ((0x2069  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR0_START         ((0x206a  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR0_END           ((0x206b  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR1_START         ((0x206c  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MMU_MAP_ADDR1_END           ((0x206d  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_PARSER_SAO_WOFFSET0         ((0x206e  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_PARSER_SAO_WOFFSET1         ((0x206f  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_PARSER_SAO_ROFFSET0         ((0x2070  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_PARSER_SAO_ROFFSET1         ((0x2071  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR0_START        ((0x2072  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR0_END          ((0x2073  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR1_START        ((0x2074  << 2) + 0xfe320000)
#define HEVC_ASSIST_FBD_MMU_MAP_ADDR1_END          ((0x2075  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_IMP_WOFFSET0          ((0x2076  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_IMP_WOFFSET1          ((0x2077  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_IMP_ROFFSET0          ((0x2078  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_IMP_ROFFSET1          ((0x2079  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_CU_WOFFSET0             ((0x207a  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_CU_WOFFSET1             ((0x207b  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_CU_ROFFSET0             ((0x207c  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_CU_ROFFSET1             ((0x207d  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_GMWM_WOFFSET            ((0x207e  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_GMWM_ROFFSET            ((0x207f  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_LRF_WOFFSET             ((0x2080  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_AV1_LRF_ROFFSET             ((0x2081  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_TLDAT_WOFFSET0        ((0x2082  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_TLDAT_WOFFSET1        ((0x2083  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_TLDAT_ROFFSET0        ((0x2084  << 2) + 0xfe320000)
#define HEVC_ASSIST_FB_MPRED_TLDAT_ROFFSET1        ((0x2085  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DFE_HI              ((0x2086  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DFE_LO              ((0x2087  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DBE0_HI             ((0x2088  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DBE0_LO             ((0x2089  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DBE1_HI             ((0x208a  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DBE1_LO             ((0x208b  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DMC_HI              ((0x208c  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_DMC_LO              ((0x208d  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_FB_HI               ((0x208e  << 2) + 0xfe320000)
#define HEVC_ASSIST_AXI_STATUS_FB_LO               ((0x208f  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_INDEX                   ((0x20a0  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_START                   ((0x20a1  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_END                     ((0x20a2  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_RPTR                    ((0x20a3  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_WPTR                    ((0x20a4  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_F_THRESHOLD               ((0x20a5  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_B_INDEX                   ((0x20a6  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_B_START                   ((0x20a7  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_B_END                     ((0x20a8  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_B_RPTR                    ((0x20a9  << 2) + 0xfe320000)
#define HEVC_ASSIST_RING_B_THRESHOLD               ((0x20aa  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_0                      ((0x20b0  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_1                      ((0x20b1  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_2                      ((0x20b2  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_3                      ((0x20b3  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_4                      ((0x20b4  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_5                      ((0x20b5  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_6                      ((0x20b6  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_7                      ((0x20b7  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_8                      ((0x20b8  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_9                      ((0x20b9  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_A                      ((0x20ba  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_B                      ((0x20bb  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_C                      ((0x20bc  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_D                      ((0x20bd  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_E                      ((0x20be  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_F                      ((0x20bf  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_G                      ((0x20c0  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_H                      ((0x20c1  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_I                      ((0x20c2  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_J                      ((0x20c3  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_K                      ((0x20c4  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_L                      ((0x20c5  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_M                      ((0x20c6  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_N                      ((0x20c7  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_O                      ((0x20c8  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_P                      ((0x20c9  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_Q                      ((0x20ca  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_R                      ((0x20cb  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_S                      ((0x20cc  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_T                      ((0x20cd  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_U                      ((0x20ce  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_V                      ((0x20cf  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_W                      ((0x20d0  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_X                      ((0x20d1  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_Y                      ((0x20d2  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_Z                      ((0x20d3  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_10                     ((0x20d4  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_11                     ((0x20d5  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_12                     ((0x20d6  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_13                     ((0x20d7  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_14                     ((0x20d8  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_15                     ((0x20d9  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_16                     ((0x20da  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_17                     ((0x20db  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_18                     ((0x20dc  << 2) + 0xfe320000)
#define HEVC_ASSIST_SCRATCH_19                     ((0x20dd  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_0                        ((0x20e0  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_1                        ((0x20e1  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_2                        ((0x20e2  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_3                        ((0x20e3  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_4                        ((0x20e4  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_5                        ((0x20e5  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_6                        ((0x20e6  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_7                        ((0x20e7  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_8                        ((0x20e8  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_9                        ((0x20e9  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_A                        ((0x20ea  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_B                        ((0x20eb  << 2) + 0xfe320000)
#define HEVC_ASSIST_DEBUG_C                        ((0x20ec  << 2) + 0xfe320000)
#define HEVC_ASSIST_MIRROR_CONFIG                  ((0x20ed  << 2) + 0xfe320000)
#define HEVC_RDMA_F_CTRL                           ((0x20f0  << 2) + 0xfe320000)
#define HEVC_RDMA_F_START_ADDR                     ((0x20f1  << 2) + 0xfe320000)
#define HEVC_RDMA_F_END_ADDR                       ((0x20f2  << 2) + 0xfe320000)
#define HEVC_RDMA_F_STATUS0                        ((0x20f3  << 2) + 0xfe320000)
#define HEVC_RDMA_F_STATUS1                        ((0x20f4  << 2) + 0xfe320000)
#define HEVC_RDMA_F_STATUS2                        ((0x20f5  << 2) + 0xfe320000)
#define HEVC_RDMA_B_CTRL                           ((0x20f8  << 2) + 0xfe320000)
#define HEVC_RDMA_B_START_ADDR                     ((0x20f9  << 2) + 0xfe320000)
#define HEVC_RDMA_B_END_ADDR                       ((0x20fa  << 2) + 0xfe320000)
#define HEVC_RDMA_B_STATUS0                        ((0x20fb  << 2) + 0xfe320000)
#define HEVC_RDMA_B_STATUS1                        ((0x20fc  << 2) + 0xfe320000)
#define HEVC_RDMA_B_STATUS2                        ((0x20fd  << 2) + 0xfe320000)
#define HEVC_VDEC_AXI_ID0                          ((0x2090  << 2) + 0xfe320000)
#define HEVC_VDEC_AXI_ID1                          ((0x2091  << 2) + 0xfe320000)
#define HEVC_VDEC_AXI_ID2                          ((0x2092  << 2) + 0xfe320000)
#define HEVC_VDEC_AXI_ID3                          ((0x2093  << 2) + 0xfe320000)
//------------------------------------------------------------------------------
// HEVC_ASSIST module level register offset
// Same as VDEC/HCODEC to avoid confusing software guy
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_VCPU_CBUS_BASE = 0x13
// -----------------------------------------------
//------------------------------------------------------------------------------
// HEVC_VCPU1 module level register offset
//------------------------------------------------------------------------------
//`include "hevc_vcpu1_regs.h"
//------------------------------------------------------------------------------
// HEVC_PARSER module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_parser_regs.h
//
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_PARSER_CBUS_BASE = 0x01
// -----------------------------------------------
// [31:0] After reset version, can be used for test scratch register
#define HEVC_PARSER_VERSION                        ((0x2100  << 2) + 0xfe320000)
// [31:16] - axi_setting
// [15]    - disable_stream_clock_gating
// [14]    - wstrb_set
// [13]    - stream_read_pause
// [7:4]   - stream_fetch_endian
// [3]     - use_parser_vbuf_wp
// [2]     - use_parser_vbuf2_wp
// [1]     - stream_fetch_busy - Read Only
// [0]     - stream_fetch_enable
#define HEVC_STREAM_CONTROL                        ((0x2101  << 2) + 0xfe320000)
#define HEVC_STREAM_START_ADDR                     ((0x2102  << 2) + 0xfe320000)
#define HEVC_STREAM_END_ADDR                       ((0x2103  << 2) + 0xfe320000)
// SW stream_buffer_wr_ptr
#define HEVC_STREAM_WR_PTR                         ((0x2104  << 2) + 0xfe320000)
#define HEVC_STREAM_RD_PTR                         ((0x2105  << 2) + 0xfe320000)
//[31:0] stream_buffer_level - read only
#define HEVC_STREAM_LEVEL                          ((0x2106  << 2) + 0xfe320000)
// [31:29] stream_buffer_hole 256*(4^0) bytes
// [28:23] stream_fifo_hole
// [22:16] stream_fifo_level
// [15]    stream_fifo_wr_ptr_update_en
// [14:8]  stream_fifo_wr_ptr
// [7]     stream_fifo_rd_ptr_update_en
// [6:0]   stream_fifo_rd_ptr
#define HEVC_STREAM_FIFO_CTL                       ((0x2107  << 2) + 0xfe320000)
// [31:26] - Reserved
// [25]    - data_length_protect_lt_8
// [24]    - align_to_emu_buffer // for AVS
// [23:20] - emu_push_bits
// [19]    - emu_3_enable // for AVS
// [18]    - emu_2_enable // for AVS
// [17]    - emu_1_enable // for AVS
// [16]    - emu_0_enable // For AVS
// [15]    - disable_shift_clock_gating
// [14]    - disable_start_code_protect
// [10]    - length_zero_startcode_en
// [9]     - length_valid_startcode_en
// [8:6]   - sft_valid_wr_position (default : 3 (at least 24 bits available))
// [5:4]   - emulate_code_length_sub_1(Default : 2)
// [3]     - emulation_auto_on_startcode(Default : 0)
// [2:1]   - start_code_length_sub_1(Default : 2)
// [0]     - stream_shift_enable(Default : 0)
#define HEVC_SHIFT_CONTROL                         ((0x2108  << 2) + 0xfe320000)
// [31:0]  - max 4-bytes start code (Default : 0x00000100)
#define HEVC_SHIFT_STARTCODE                       ((0x2109  << 2) + 0xfe320000)
// [31:0]  - max 4-bytes emulate code (Default : 0x00000300)
#define HEVC_SHIFT_EMULATECODE                     ((0x210a  << 2) + 0xfe320000)
// Read
// shift_buffer_ready,  // 31
// stream_fifo_ready,   // 30
// shift_buffer_enough, // 29
// startcode_found,     // 28
// stream_fifo_rd_ptr,     // 27:25
// shift_buffer_wr_ptr,    // 24:21
// shift_buffer_rd_offset, // 20:18
// 2'h0,                  // 17:16
// shift_buffer_start_flag[7:0], // 15:8
// av1_enable ? gmc_status : shift_buffer_emulate_count, // 7:4
// start_code_protect_en, // 3
// startcode_searching, // 2
// emulation_check_on, // 1
// startcode_check_on  // 0
// Write
// [2]     - startcode_searching
// [1]     - emulation_check_on
// [0]     - startcode_check_on
#define HEVC_SHIFT_STATUS                          ((0x210b  << 2) + 0xfe320000)
// [31:0] hevc_shifted_data - read only
#define HEVC_SHIFTED_DATA                          ((0x210c  << 2) + 0xfe320000)
// [31:0] shift_byte_count[31:0]
#define HEVC_SHIFT_BYTE_COUNT                      ((0x210d  << 2) + 0xfe320000)
// [31:28] - shift_byte_count[35:32] -- READ
// [27:20] - element_read_data[31:24] -- READ
// [31:16] - av1_element_n
// [15]    - Reserved
// [14]    - start_av1_gmc_params_read
// [13]    - av1_gmc_params_intra_only
// [12]    - av1_gmc_params_allow_hp
// [11]    - av1_element
// [10]    - bytealign
// [9]     - signed_element
// [8]     - start_element_read
// [7]     - shift_busy
// [6:0]   - shift_bits
#define HEVC_SHIFT_COMMAND                         ((0x210e  << 2) + 0xfe320000)
// 31:8    - element_read_data[23:0]
//  7:2    - element_read_length
//  1:0    - element_read_state
#define HEVC_ELEMENT_RESULT                        ((0x210f  << 2) + 0xfe320000)
// [31:16] - cabac_buffer
// [15]    - cabac_buffer_init
// [14]    - cabac_context_init
// [13]    - disable_cabac_clock_gating
// [12]    - cabac_init_flag
// AV1  --
// [3:2]   - av1_cdf_q_index
// VP9  --
// [11]    - Reserved
// [10]    - VP9_init_mv
// [9]     - VP9_init_ref_mode
// [8]     - VP9_init_if_y_mode
// [7]     - VP9_init_intra_inter
// [6]     - VP9_init_inter_mode
// [5]     - VP9_init_coef
// [4]     - VP9_init_tx_mode
// [3]     - VP9_init_skip
// [2]     - VP9_init_partition
// [1]     - VP9_key_frame
// [0]     - cabac_enable(Default : 0)
#define HEVC_CABAC_CONTROL                         ((0x2110  << 2) + 0xfe320000)
// VVC-- When vvc_enable
// [29]    - disableSMForLFNST(ExplicitScalingListUsed & DisableScalingMatrixForLfnstBlks)
// [28]    - ExplicitScalingListUsed (sh_explicit_scaling_list_used_flag)
// [27]    - Reserved (UseCiip before)
// [26]    - UseMTS
// [25]    - UseIntraMTS
// [24]    - UseInterMTS
// [23]    - UseLFNST
// [22]    - TransformSkipEnabledFlag
// [21:19] - sps_log2_transform_skip_max_size_minus2 0-4x4
// [18:16] - VVCminCUSize 0-4x4, 1-8x8, 2-16x16, 3-32x32, 4-64x64, 5-128x128
// [15:13] - MaxCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 4-128x128, 7-4x4
// [12:10] - MinCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 4-128x128, 7-4x4
// [9]     - slice_sao_luma_flag
// [8]     - slice_sao_chroma_flag
// [7:2]   - slice_quant
// [1:0]   - slice_type
// HEVC
// [31:25] - chromaQPOffset_U
// [24:18] - chromaQPOffset_V
// [17:16] - MaxTrSize 0-4x4, 1-8x8, 2-16x16, 3-32x32
// [15:14] - MinTrSize 0-4x4, 1-8x8, 2-16x16, 3-32x32
// AVS3-- When avs3_p1
// [13:11] - MaxCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 4-128x128
// [10:8]  - MinCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 4-128x128
// HEVC
// [13:12] - MaxCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64
// [11:10] - MinCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64
// [9]     - slice_sao_luma_flag
// [8]     - slice_sao_chroma_flag
// VP9 -- When vp9_enable
// [13:11] - MaxCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 7-4x4
// [10:8]  - MinCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64, 7-4x4
// [7:2]   - slice_quant
// [1:0]   - slice_type
// AVS2
// [13:12] - MaxCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64
// [11:10] - MinCUSize 0-8x8, 1-16x16, 2-32x32, 3-64x64
// [9]     - avs2_use_DQP
// [8]     - slice_quant[6]
// [7:2]   - slice_quant
// [1:0]   - slice_type
#define HEVC_PARSER_SLICE_INFO                     ((0x2111  << 2) + 0xfe320000)
// bit[16]  - 0:command, 1:address(will auto increase when write command)
// bit[15:0]- command or addr
#define HEVC_PARSER_CMD_WRITE                      ((0x2112  << 2) + 0xfe320000)
// [31:16] - parser_free_clock_enable
// [15]    - disable_parser_core_clock_gating
// [14:7]  - Reserved
// [6]     - vvc_bLowDelay
// [5]     - vvc_BiDirPred
// [4]     - entropy_coding_sync_enable
// [3]     - h265_context_sync_copy_start(Write) h265_context_sync_copy_busy(Read)
// [2]     - h265_context_sync_store_en
// [1]     - h265_context_use_hi
// [0]     - parser_core_enable(Default : 0) not used now
#define HEVC_PARSER_CORE_CONTROL                   ((0x2113  << 2) + 0xfe320000)
// [31:16] - pre_parser_cmd
// [15]    - start_cmd_fetch/fetch_busy
// [14]    - parser_cmd_ready
// [13]    - pre_parser_cmd_ready
// [12]    - do_not_wait_if_busy
// [11:8]  - cmd_fetch_status // Read-only
// [7:0]   - cmd_fetch_addr
#define HEVC_PARSER_CMD_FETCH                      ((0x2114  << 2) + 0xfe320000)
// [31:16] - parser_cmd
// [9:5]   - parser_function
// [4:0]   - cmd_status
#define HEVC_PARSER_CMD_STATUS                     ((0x2115  << 2) + 0xfe320000)
// [31]    - end_of_picture
// [30]    - uiLeft
// [39]    - uiTop
// [28]    - uiTopRight
// [27:24] - reserved
// [23:12] - uiLin
// [11:0]  - uiCol
#define HEVC_PARSER_LCU_INFO                       ((0x2116  << 2) + 0xfe320000)
// For VVC
// 31    - vvc_UseDualITree
// 30    - vvc_mono
// 29    - BDPCMEnabledFlag
// 28    - vvc_UseISP
// 27    - vvc_UseMRL
// 26    - vvc_UseMIP
// 25    - vvc_UseLMChroma
// 24    - TB_64_FLAG
// 23    - JointCbCrEnabledFlag
// For other formats
// 30    - avs3_bi_mid_ptr  // (ctx->ptr - ctx->refp[0][REFP_0].ptr == ctx->refp[0][REFP_1].ptr - ctx->ptr)
// 29:28 - min_cu_size_qp_delta
// 27    - cu_qp_delta_enabled_flag
// 26    - amp_enabled_flag
// 25:23 - max_num_merge_cand
// 22    - mvd_l1_zero_flag
// 21:16 - num_ref_idx_l1_active
// 15:10 - num_ref_idx_l0_active
// 9:7   - max_transform_hierarchy_depth_inter
// 6:4   - max_transform_hierarchy_depth_intra
// 3     - transquant_bypass_enable_flag
// 2     - constrained_intra_pred_flag
// 1     - transform_skip_enabled_flag
// 0     - sign_data_hiding_flag
#define HEVC_PARSER_HEADER_INFO                    ((0x2117  << 2) + 0xfe320000)
#define HEVC_PARSER_RESULT_0                       ((0x2118  << 2) + 0xfe320000)
#define HEVC_PARSER_RESULT_1                       ((0x2119  << 2) + 0xfe320000)
#define HEVC_PARSER_RESULT_2                       ((0x211a  << 2) + 0xfe320000)
#define HEVC_PARSER_RESULT_3                       ((0x211b  << 2) + 0xfe320000)
// For HEVC
// bit[31:24] - quant[47:40]
// bit[23:16] - quant[39:32]
// For VP9
// bit[31:24] - intra_flag
// bit[23:16] - SplitFlag_4
// bit[15:8]  - SkipFlag
// bit[7]     - SliceEnd|end_of_picture
// bit[6:3]   - SplitFlag_8
// bit[2:1]   - SplitFlag_16
// bit[0]     - SplitFlag_32
#define HEVC_CABAC_TOP_INFO                        ((0x211c  << 2) + 0xfe320000)
// For VVC
// Bit [31:24] - CuChromaQpOffsetSubdivInter
// Bit [23:16] - CuQpDeltaSubdivInter
// Bit [15: 8] - CuChromaQpOffsetSubdivIntra
// Bit [ 7: 0] - CuQpDeltaSubdivIntra
// For HEVC
// bit[31:0]  - quant[31:0]
// For VP9
// bit [31:24] - vp9_top_eob_v
// bit [23:16] - vp9_top_eob_u
// bit [15:0] - vp9_top_eob_y
#define HEVC_CABAC_TOP_INFO_2                      ((0x211d  << 2) + 0xfe320000)
// For HEVC
// bit[31:24] - quant[47:40]
// bit[23:16] - quant[39:32]
// For VP9
// bit[31:24] - Reserved
// bit[23:16] - SplitFlag_4
// bit[15:8]  - SkipFlag
// bit[7]     - Reserved
// bit[6:3]   - SplitFlag_8
// bit[2:1]   - SplitFlag_16
// bit[0]     - SplitFlag_32
#define HEVC_CABAC_LEFT_INFO                       ((0x211e  << 2) + 0xfe320000)
// For HEVC
// bit[31:0]  - quant[31:0]
// For VP9
// bit [31:24] - vp9_left_eob_v
// bit [23:16] - vp9_left_eob_u
// bit [15:0] - vp9_left_eob_y
#define HEVC_CABAC_LEFT_INFO_2                     ((0x211f  << 2) + 0xfe320000)
// [31:29] - stream_buffer_empty_int_ctl (32bytes - 4k bytes) (default : 4 : 512 bytes interrupt)
// [28:26] - stream_fifo_empty_int_ctl (0 - 128)(default : 0 - 0 byte interrupt)
// [25]    - stream_buffer_empty_int_cpu_enable
// [24]    - stream_buffer_empty_int_amrisc_enable
// [23]    - stream_fifo_empty_int_cpu_enable
// [22]    - stream_fifo_empty_int_amrisc_enable
// [15]    - disable_parser_clock_gating
// [10]    - fed_fb_slice_done_int_cpu_enable
// [9]     - fed_fb_slice_done_int_amrisc_enable
// [8]     - dec_done_int_cpu_enable
// [7]     - dec_done_int_amrisc_enable
// [6]     - cmd_done_int_cpu_enable
// [5]     - cmd_done_int_amrisc_enable
// [4]     - startcode_found_int_cpu_enable
// [3]     - startcode_found_int_amrisc_enable
// [2]     - parser_int_cpu_level (default : 0(pulse))
// [1]     - parser_int_amrisc_level (default : 0(pulse))
// [0]     - parser_int_enable(Default : 0)
#define HEVC_PARSER_INT_CONTROL                    ((0x2120  << 2) + 0xfe320000)
// [7]     - stream_empty_int_cpu
// [6]     - stream_empty_int_amrisc
// [3]     - fed_fb_slice_done_int
// [2]     - dec_done_int
// [1]     - cmd_done_int
// [0]     - startcode_found_int
#define HEVC_PARSER_INT_STATUS                     ((0x2121  << 2) + 0xfe320000)
// [31]    - parser_mpred_if_busy  -- Read Only
// [12]    - alf_with_sao  -- For Dual Core fb_write
// [11]    - disable_fast_Coeff_Done
// [10]    - disable_parser_alf_if_clock_gating
// [9]     - parser_alf_if_en
// [8]     - sao_sw_pred_enable
// [7]     - sao_top_save_even_no_sao
// [6]     - disable_parser_sao_if_clock_gating
// [5]     - parser_sao_if_en
// [4]     - scaler_if_leave_one_more_space
// [3]     - disable_parser_mpred_if_clock_gating
// [2]     - parser_mpred_if_en
// [1]     - disable_parser_scaler_if_clock_gating
// [0]     - parser_scaler_if_en
#define HEVC_PARSER_IF_CONTROL                     ((0x2122  << 2) + 0xfe320000)
// [31:16] PicHeightInLumaSamples
// [15:0]  PicWidthInLumaSamples
#define HEVC_PARSER_PICTURE_SIZE                   ((0x2123  << 2) + 0xfe320000)
// [31]    - start_lcu_mpred_cmd
// [30]    - lcu_decoding_start
// [29]    - do_not_wait_if_busy
// [23:0]  - lcu_idx
#define HEVC_PARSER_LCU_START                      ((0x2124  << 2) + 0xfe320000)
// [31:30] - bit_depth_chroma_minus8
// [29:24] - MAX_QP
// [23:20] - qpBdOffsetC
// [19:16] - qpBdOffsetY
// [15:12] - pcm_sample_bit_depth_chroma
// [11:8]  - pcm_sample_bit_depth_luma
// [7:6]   - max_pcm_luma_coding_block_size
// [5:4]   - min_pcm_luma_coding_block_size
// [3:2]   - bit_depth_luma_minus8
// [1]     - enable_negative_quant
// [0]     - pcm_enabled_flag
#define HEVC_PARSER_HEADER_INFO2                   ((0x2125  << 2) + 0xfe320000)
// Read Only
// bit[23]    - 1'b1
// bit[22]    - Reserved
// bit[21:16] - quant_V
// bit[15]    - 1'b1
// bit[14]    - Reserved
// bit[13:8]  - quant_U
// bit[7]     - 1'b1
// bit[6]     - Reserved
// bit[5:0]   - quant_Y
#define HEVC_PARSER_QUANT_READ                     ((0x2126  << 2) + 0xfe320000)
#define HEVC_PARSER_RESERVED_27                    ((0x2127  << 2) + 0xfe320000)
// bit[15:8]  - skip_addr_SaoOffData
// bit[7:0]   - skip_addr_SaoMerge
#define HEVC_PARSER_CMD_SKIP_0                     ((0x2128  << 2) + 0xfe320000)
// bit[31:24] - skip_point_coding_unit_slice_type_RET
// bit[23:16] - skip_point_coding_unit_slice_type_B
// bit[15:8]  - skip_point_coding_unit_slice_type_P
// bit[7:0]   - skip_point_coding_unit_slice_type_I
#define HEVC_PARSER_CMD_SKIP_1                     ((0x2129  << 2) + 0xfe320000)
// bit[31:24] - reserved
// bit[23:16] - skip_point_coding_unit_pred_mode_RET
// bit[15:8]  - skip_point_coding_unit_pred_mode_INTER
// bit[7:0]   - skip_point_coding_unit_pred_mode_INTRA
#define HEVC_PARSER_CMD_SKIP_2                     ((0x212a  << 2) + 0xfe320000)
// Write :
// [24:16] context_addr for dec_Bin
// [15:0]  parser_cmd
// Read result:
// cabac_context_decodeBin,       // 31
// cabac_context_decodeBinEP,     // 30
// cabac_context_decodeBinTrm,    // 29
// cabac_context_decodeBinBit,    // 28
// parser_command,                // 27:22
// cabac_context_ready,           // 21
// cmd_status,                    // 20:16
// cabac_manual_data              // 15:0
//
#define HEVC_PARSER_MANUAL_CMD                     ((0x212b  << 2) + 0xfe320000)
// bit [12:0] - Read address :
//          address 0-255 stream_fifo (128x64)
//          address 256-319 context_mem (256x7)
//          address 512-639 parser_cmd_mem (256x16)
//          address 0x400-0xfff vp9_count_mem(768x96)
//          address 0x1000-0x11ff vp9_prob_mem(512x32)
#define HEVC_PARSER_MEM_RD_ADDR                    ((0x212c  << 2) + 0xfe320000)
// bit [9:0] - Write address :
//          address 0-255 stream_fifo (128x64)
//          address 512-639 parser_cmd_mem (256x16)
//          address 0x400-0xfff vp9_count_mem(768x96)
//          address 0x1000-0x11ff vp9_prob_mem(512x32)
#define HEVC_PARSER_MEM_WR_ADDR                    ((0x212d  << 2) + 0xfe320000)
// bit[31:0] read/write data
#define HEVC_PARSER_MEM_RW_DATA                    ((0x212e  << 2) + 0xfe320000)
// [31:20] sao_lcu_x
// [19:8]  sao_lcu_y
// [7] sao_lcu_xy_update
// [6:2] reserved
// [1] sao_wait_up_read
// [0] sao_wait_write
#define HEVC_SAO_IF_STATUS                         ((0x2130  << 2) + 0xfe320000)
// Y_offset_3,    // 31:26
// Y_offset_2,    // 25:20
// Y_offset_1,    // 19:14
// Y_offset_0,    // 13:8
// Y_typeAuxInfo[3:0], // 7:4
// Y_typeIdc,     // 3:1 [0, 1, 2, 3]-EO, [4,5]-BO+Y_typeAuxInfo[4]
// Y_modelIdc     // 0
#define HEVC_SAO_IF_DATA_Y                         ((0x2131  << 2) + 0xfe320000)
#define HEVC_SAO_IF_DATA_U                         ((0x2132  << 2) + 0xfe320000)
#define HEVC_SAO_IF_DATA_V                         ((0x2133  << 2) + 0xfe320000)
#define HEVC_STREAM_SWAP_ADDR                      ((0x2134  << 2) + 0xfe320000)
// bit[31:24] - swap_wrrsp_count
// bit[23:16] - swap_d_count (Read Only)
// bit[15:8]  - swap_a_count (Read Only) (7:0 or 9:2)
// bit [7] - swap busy (Read Only)
// bit [6:4] - swap_d_count[10:8] (Read Only)
// bit [3] - swap_a_count[10] (Read Only)
// bit [2] - swap_wrrsp_count_update
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - swap active
#define HEVC_STREAM_SWAP_CTRL                      ((0x2135  << 2) + 0xfe320000)
// bit[8:4] if_monitor_rd_idx
// bit[3:2] Reserved
// bit[1]   Clear all count
// bit[0]   Enable/Disable monitor
#define HEVC_PARSER_IF_MONITOR_CTRL                ((0x2136  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- iqit_if_active_count
//   1  -- iqit_if_wait_count
//   2  -- mpred_if_active_count
//   3  -- mpred_if_wait_count
//   4  -- sao_if_active_count
//   5  -- sao_if_wait_count
//   6  -- alf_if_active_count
//   7  -- alf_if_wait_count
//  31  -- {
//            interface_ready[15:0],
//            interface_valid[15:0]
//         }
//interface_ready <= {
//		    12'h0,
//                  alf_rdy_parser,
//                  sao_rdy_parser,
//                  mpred_rdy_parser,
//		    TReady_scaler
//                 };
//interface_valid <= {
//		    12'h0,
//		    parser_vld_alf,
//		    parser_vld_sao,
//		    parser_valid_mpred,
//		    TValid_scaler
//                 };
#define HEVC_PARSER_IF_MONITOR_DATA                ((0x2137  << 2) + 0xfe320000)
//`define HEVC_IQIT_IF_WAIT_CNT        8'h36
//`define HEVC_MPRED_IF_WAIT_CNT       8'h37
//`define HEVC_SAO_IF_WAIT_CNT         8'h38
// [31:0] packet_length_count
#define HEVC_STREAM_PACKET_LENGTH                  ((0x2139  << 2) + 0xfe320000)
// [31]   data_length_protect_enable
// [30]   data_protect_fill_00_enable
// [29]   data_protect_fill_ff_enable
// [28:0] data_length_protect_count
#define HEVC_SHIFT_LENGTH_PROTECT                  ((0x213a  << 2) + 0xfe320000)
// [31:0] skip_count_blk44 -- RW
#define HEVC_SKIP_COUNT_BLK44                      ((0x213b  << 2) + 0xfe320000)
// Write
// bit[8] -- clear_all_quant_count
// bit[2:0] -- read_idx
// Read
// For H265 - QUANT0-Y, QUANT1-Cb, QUANT2-Cr
// For AVS2 - QUANT0-qb
// For VP9  - QUANT0-YDC, QUANT1-YAC, QUANT3-CDC, QUANT3-CAC
// [31:0] idx 0 - blk88_count
//            1 - QUANT_1_COUNT
//            2 - QUANT_1_COUNT
//            3 - {quant_1_max, quant_1_min, quant_0_max, quant_0_min}
//            4 - QUANT_2_COUNT
//            5 - QUANT_3_COUNT
//            6 - {quant_3_max, quant_3_min, quant_2_max, quant_2_min}
#define HEVC_QUANT_COUNT_BLK44                     ((0x213c  << 2) + 0xfe320000)
// bit[3:0] parser_debug_idx
#define HEVC_PARSER_DEBUG_IDX                      ((0x213e  << 2) + 0xfe320000)
// bit[31:0] parser_debug_dat -- read only
#define HEVC_PARSER_DEBUG_DAT                      ((0x213f  << 2) + 0xfe320000)
// bit[31:27] - av1_status
// bit[26] - change_av1_status
// bit[25:23]  - Reserved
// bit[22]    - vp9_second_pu_use_if_busy_2
// bit[21]    - parser_mpred_if_busy_when_pu_mpred_busy
// bit[20:18]  - Reserved
// bit[17] - av1_decode_start(W)/av1_decode_busy
// bit[16] - av1_enable
// bit[15:9]  - Reserved
// bit[8]   - force_skip_1 (SEG_LVL_SKIP)
// bit[7:3] - vp9_status
// bit[2] - change_vp9_status
// bit[1] - vp9_decode_start(W)/vp9_decode_busy
// bit[0] - vp9_enable
#define VP9_CONTROL                                ((0x2140  << 2) + 0xfe320000)
// bit[15:8]- vp9_emd_cmd_parameter
// bit[3]   - vp9_emd_cmd_busy
// bit[2:0] - vp9_emd_command (bit[7]-start/busy)
//            0 - vp9_read
//                   (
//                      input : bit[15:8] - prob,
//                              bit[7:4] - vp9_read_literal_bits(1-16 bits)
//                      output : bit[31:16] - result)
//                   )
//            1 - vp9_diff_update_prob
//                   (
//                      input : bit[7:4] - function:
// `define vp9_read_tx_mode_prob     0
// `define vp9_read_coef_prob        1
// `define vp9_read_skip_prob        2
// `define vp9_read_inter_mode_prob  3
// `define vp9_read_interp_prob      4
// `define vp9_read_intra_inter_prob 5
// `define vp9_read_comp_inter_prob  6
// `define vp9_read_comp_ref_prob    7
// `define vp9_read_single_ref_prob  8
// `define vp9_read_if_y_mode_prob   9
// `define vp9_read_partition_prob  10
// `define vp9_read_mv_prob         11
//                              bit[29:16] - total loop times
//                              bit[31:30] - probs_common
//                      output : bit[15:8] - prob)
//                   )
#define VP9_EMD_CMD                                ((0x2141  << 2) + 0xfe320000)
// vp9_top_y_mode[31:0]
#define VP9_TOP_Y_MODE_0                           ((0x2142  << 2) + 0xfe320000)
// vp9_top_y_mode[63:32]
#define VP9_TOP_Y_MODE_1                           ((0x2143  << 2) + 0xfe320000)
// vp9_left_y_mode[31:0]
#define VP9_LEFT_Y_MODE_0                          ((0x2144  << 2) + 0xfe320000)
// vp9_left_y_mode[63:32]
#define VP9_LEFT_Y_MODE_1                          ((0x2145  << 2) + 0xfe320000)
// bit[31] - 0:write_vp9_quant, 1:write_vp9/av1_seg_feature
// For write_vp9_seg_feature:
// bit[24:22] - seg_id
// bit[21]    - seg_q_enable
// bit[20]    - seg_q_sign
// bit[19:12] - seg_q_abs
// bit[11]    - seg_lf_enable
// bit[10]    - seg_lf_sign
// bit[9:4]   - seg_lf_abs
// bit[3]     - seg_ref_enable
// bit[2:1]   - seg_ref_abs
// bit[0]     - seg_skip_enable
// For write_av1_seg_feature:
// bit[27:25]   - last_active_segid (only for segment 0)
// bit[24:22] - seg_id
// bit[21]    - segid_preskip (only for segment 0)
// bit[20:12] - qindex
// bit[6] - av1_seg_qindex_enable
// bit[5] - av1_seg_ref_enable
// bit[4:2] - av1_seg_ref_abs
// bit[1] - av1_seg_skip_enable
// bit[0] - av1_seg_gmv_enable
// For write_vp9_quant:
// bit[19:16] - Write index : Seg_0_Y-0, Seg_0_UV-1, ... Seq_7_Y-14, Seq_7_UV-15
// bit[15:8] - AC quant
// bit[7:0]  - DC quant
#define VP9_QUANT_WR                               ((0x2146  << 2) + 0xfe320000)
// bit [31:16] - vp9_inter_mode_top/{8'h0, vp9_seg_pred_top}
// bit [15:0] - vp9_top_tx_mode (odd/even mi has same tx_mode)
#define HEVC_CABAC_TOP_INFO_3                      ((0x2147  << 2) + 0xfe320000)
// bit [31:16] - vp9_inter_mode_left/{8'h0, vp9_seg_pred_left}
// bit [15:0] - vp9_left_tx_mode (odd/even mi has same tx_mode)
#define HEVC_CABAC_LEFT_INFO_3                     ((0x2148  << 2) + 0xfe320000)
// bit [31:16] - ref_frame[1]
// bit [15:0]  - ref_frame[0]
#define HEVC_CABAC_TOP_INFO_4                      ((0x2149  << 2) + 0xfe320000)
// bit [31:16] - ref_frame[1]
// bit [15:0]  - ref_frame[0]
#define HEVC_CABAC_LEFT_INFO_4                     ((0x214a  << 2) + 0xfe320000)
// bit [31:16]  - interp_filter
// bit [15:8]   - Reserved
// bit [7:0]    - vp9_seg_pred_top
#define HEVC_CABAC_TOP_INFO_5                      ((0x214b  << 2) + 0xfe320000)
// bit [31:16]  - interp_filter
// bit [15:8]   - Reserved
// bit [7:0]    - vp9_seg_pred_left
#define HEVC_CABAC_LEFT_INFO_5                     ((0x214c  << 2) + 0xfe320000)
// bit[31]    - operation start (read : busy)
// bit[30:28] - operation_endian
// bit[27:24] - Reserved
// bit[23:22] - operation_mem 00:prob_mem, 01:count_mem
// bit[21:20] - operation_cmd 0:clear, 1-store, 2-load
// bit[19:10] - operation_end_addr
// bit[9:0] - operation_start_addr
#define VP9_MEM_OPERATION                          ((0x214d  << 2) + 0xfe320000)
// For VVC ------
// bit[31:16] - tree_info_intra_Y // Intra-Frame minQT/maxBTD/maxBTSize/maxTTSize
// bit[31:16] - tree_info_inter   // Inter-Frame minQT/maxBTD/maxBTSize/maxTTSize
// bit[15:0]  - tree_info_intra_C // minQT/maxBTD/maxBTSize/maxTTSize
// For VP9 ------
// bit[27]    - vp9_seg_pred_info_3
// bit[26]    - vp9_seg_abs_delta
// bit[25]    - vp9_seg_temporal
// bit[24]    - vp9_seg_update_map
// bit[23]    - vp9_seg_enable
// bit[22]    - vp9_lossless_use_set
// bit[21]    - vp9_lossless_set_data
// bit[20]    - vp9_swap_Y_MODE_with_INFO45
// bit[19]    - vp9_allow_hp
// bit[18:16] - vp9_interp_filter
// bit[15]    - vp9_intra_frame
// bit[14:12] - vp9_tx_mode
// bit[11:10] - vp9_ref_mode // SINGLE_REFERENCE(0), COMPOUND_REFERENCE(1), REFERENCE_MODE_SELECT(2)
// bit[9]   - VPX_BITS_10
// bit[8] - ref_frame_bias[2]
// bit[7] - ref_frame_bias[1]
// bit[6] - ref_frame_bias[0]
// [5:4] - comp_var_ref[1]
// [3:2] - comp_var_ref[0]
// [1:0] - comp_fixed_ref
// For AVS3 ------  avs3_split_param
// bit[31]    -- secondary_transform_enable_flag
// bit[30]    -- affine_enable_flag
// bit[29]    -- smvd_enable_flag
// bit[28]    -- ipcm_enable_flag
// bit[27]    -- amvr_enable_flag
// bit[26]    -- umve_enable_flag
// bit[25]    -- emvr_enable_flag
// bit[24]    -- ipf_enable_flag
// bit[23]    -- tscpm_enable_flag
// bit[22]    -- dt_intra_enable_flag
// bit[21:20] -- log2_max_dt_size_minus4
// bit[19:17] -- log2_lcu_size_minus2
// bit[16:15] -- log2_min_cu_size_minus2
// bit[14:13] -- log2_max_part_ratio_minus2
// bit[12:10] -- max_split_times_minus6
// bit[9]     -- VPX_BITS_10
// bit[8]     -- Reserved
// bit[7:5]   -- log2_min_qt_size_minus2
// bit[4:2]   -- log2_max_bt_size_minus2
// bit[1:0]   -- log2_max_eqt_size_minus3
#define VP9_DECODING_INFO                          ((0x214f  << 2) + 0xfe320000)
// [7]   -- segment_id_map_from_shadow
// [6]   -- segment_id_map_to_shadow
// [5]   -- shadow_rw_addr_update
// [4:0] -- shadiw_rw_addr
#define VP9_SHADOW_CTRL                            ((0x2150  << 2) + 0xfe320000)
// [31:0] -- shadow_rw_data
#define VP9_SHADOW_DATA                            ((0x2151  << 2) + 0xfe320000)
// bit[31:22]  - Reserved
// bit[21]    - parser_mpred_if_busy_when_pu_mpred_busy
// bit[20:13]  - Reserved
// bit[12]  - vvc_enable
// bit[11]  - avs3_p1
// bit[10]  - avs2_init_left_quant
// bit[9]   - avs2_init_delta_quant
// bit[8]   - avs2_trans_size_when_no_present
// bit[7:3] - avs2_status
// bit[2] - change_avs2_status
// bit[1] - avs2_decode_start(W)/avs2_decode_busy
// bit[0] - avs2_enable
#define AVS2_CONTROL                               ((0x2152  << 2) + 0xfe320000)
// CASE VVC
// bit[31] - vvc_force_zero_hold_enable
// bit[30:29] - Reserved
// bit[28:26] - ChromaQpOffsetListLen
// bit[25] - UseChromaQpAdj
// bit[24] - DepQuantEnabledFlag
// bit[23] - UseDQP
// bit[22] - PLTMode
// bit[21] - IBCFlag
// bit[20:18] - MaxNumIBCMergeCand (IBC_MRG_MAX_NUM_CANDS-sps_six_minus_max_num_ibc_merge_cand)
// bit[17] - SignDataHidingEnabledFlag
// bit[16] - TSResidualCodingDisabledFlag
// bit[15:14] - ccAlfFilterCount_Cb
// bit[13:12] - ccAlfFilterCount_Cr
// bit[11] - CcAlfCbEnabledFlag
// bit[10] - CcAlfCrEnabledFlag
// bit[9] - CCALFEnabledFlag
// bit[8:6] - numAlternativesChroma_m1
// bit[5] - slice_alf_enable_Y
// bit[4] - slice_alf_enable_U
// bit[3] - slice_alf_enable_V
// bit[2:0] - NumAlfApsIdsLuma(sh_num_alf_aps_ids_luma)
// CASE AVS2
// bit[31] - reserved
// bit[30:28] - avs2_num_of_references
// bit[27] - background_pred_flag
// bit[11] multi_hypothesis_skip_enable (b_mhpskip_enabled)
// bit[10]  dual_hypothesis_prediction_enable (dhp_enabled)
// bit[9] - weighted_skip_enable (wsm_enabled)
// bit[8] - asynmetric_motion_partitions_enable (Asymmetric Motion Partitions - inter_amp_enable)
// bit[7] - useNSIP (nonsquare_intra_prediction_enable)
// bit[6] - secT_enabled (secondary_transform_enable_flag)
// bit[5] - slice_alf_enable_Y
// bit[4] - slice_alf_enable_U
// bit[3] - slice_alf_enable_V
// bit[2] - slice_sao_enable_Y
// bit[1] - slice_sao_enable_U
// bit[0] - slice_sao_enable_V
// CASE AVS3 Phase 1
// bit[31:28] - num_of_hmvp_cand
// bit[27]    - affine_subblock_size_idx
// bit[26]    - position_based_transform_enable_flag
#define AVS2_DEC_INFO                              ((0x2153  << 2) + 0xfe320000)
// bit[12:10] av1_CUSize
// bit[9:5]   av1_CU_Y
// bit[4:0]   av1_CU_X
#define AV1_PARSER_RESULT_0                        ((0x2154  << 2) + 0xfe320000)
#define AV1_PARSER_RESULT_1                        ((0x2155  << 2) + 0xfe320000)
#define AV1_PARSER_RESULT_2                        ((0x2156  << 2) + 0xfe320000)
#define AV1_PARSER_RESULT_3                        ((0x2157  << 2) + 0xfe320000)
// bit[29]    - reference_mode
// bit[28]    - segmentation_temporal_update
// bit[27]    - allow_high_precision_mv
// bit[26]    - cur_frame_force_integer_mv
// bit[25]    - allow_warped_motion
// bit[24]    - switchable_motion_mode
// bit[23]    - enable_interintra_compound
// bit[22]    - reserved
// bit[21]    - segmentation_update_map
// bit[20]    - reduced_tx_set
// bit[19:18] - cdef_bits
// bit[17:16] - tx_mode
// bit[15] - enable_filter_intra
// bit[14] - allow_screen_content_tools
// bit[13] - subsampling_x
// bit[12] - subsampling_x
// bit[11] - color_range
// bit[10] - VPX_BITS_10
// bit[9] - mono_chrome
// bit[8] - allow_intrabc
// bit[7:5] - Reserved
// bit[4] - reset_av1_seg_qindex
// bit[3] - segmentation_enabled
// bit[2] - intra_only
// bit[1] - disable_cdf_update
// bit[0] - use_128x128_superblock
#define AV1_DEC_INFO                               ((0x2158  << 2) + 0xfe320000)
// For VVC
// From slice_ph_decoding_flags_2
// bit[31]     - DisFracMMVD (ph_fpel_mmvd_enabled_flag)
// bit[30]     - MvdL1ZeroFlag (ph_mvd_l1_zero_flag)
// bit[29]     - BdofDisabledFlag (ph_bdof_disabled_flag)
// bit[28]     - DmvrDisabledFlag (ph_dmvr_disabled_flag)
// bit[27]     - ProfDisabledFlag (ph_prof_disabled_flag)
// From sps_decoding_flags_2
// bit[15]     - RPL1CopyFromRPL0Flag (sps_rpl1_same_as_rpl0_flag)
// bit[14]     - WrapAroundEnabledFlag (sps_ref_wraparound_enabled_flag)
// bit[13]     - SPSTemporalMVPEnabledFlag (sps_temporal_mvp_enabled_flag)
// bit[12]     - SbTMVPEnabledFlag (sps_sbtmvp_enabled_flag)
// bit[11]     - AMVREnabledFlag (sps_amvr_enabled_flag)
// bit[10]     - BDOFEnabledFlag (sps_bdof_enabled_flag)
// bit[9]      - BdofControlPresentInPhFlag (sps_bdof_control_present_in_ph_flag)
// bit[8]      - UseSMVD (sps_smvd_enabled_flag)
// bit[7]      - UseDMVR (sps_dmvr_enabled_flag)
// bit[6]      - DmvrControlPresentInPhFlag (sps_dmvr_control_present_in_ph_flag)
// bit[5]      - UseMMVD (sps_mmvd_enabled_flag)
// bit[4]      - FpelMmvdEnabledFlag (sps_mmvd_fullpel_only_flag)
// bit[3:1]    - MaxNumMergeCand (MRG_MAX_NUM_CANDS-sps_six_minus_max_num_merge_cand)
// bit[0]      - Reserved
// For AV1
// bit[31]    - enable_jnt_comp
// bit[30]    - enable_masked_compound
// bit[29]    - enable_dual_filter
// bit[28:26] - frame_interp_filter
// bit[25:13] - mi_rows/2
// bit[12:0]  - mi_cols/2
#define AV1_DEC_INFO_2                             ((0x2159  << 2) + 0xfe320000)
// For VVC
// bit[15]     - UseSBT (sps_sbt_enabled_flag)
// bit[14]     - UseAffine (sps_affine_enabled_flag)
// bit[13:11]  - MaxNumAffineMergeCand (5-sps_five_minus_max_num_subblock_merge_cand)
// bit[10]     - UseAffineType (sps_affine_type_flag)
// bit[9]      - AffineAmvrEnabledFlag (sps_affine_amvr_enabled_flag)
// bit[8]      - UsePROF (sps_affine_prof_enabled_flag)
// bit[7]      - ProfControlPresentInPhFlag (sps_prof_control_present_in_ph_flag)
// bit[6]      - UseBcw (sps_bcw_enabled_flag)
// bit[5]      - UseCiip (sps_ciip_enabled_flag)
// bit[4]      - UseGeo (sps_gpm_enabled_flag)
// bit[3:1]    - MaxNumGeoCand (sps_max_num_merge_cand_minus_max_num_gpm_cand)
// bit[0]      - Reserved
// For AV1
// bit[31:10] reserved
// bit [9] skip_mode_flag
// bit [8] skip_mode_allowed // not used
// bit [7:4] ref_frame_idx_1
// bit [3:0] ref_frame_idx_0
#define AV1_DEC_INFO_3                             ((0x215a  << 2) + 0xfe320000)
// bit[31]    - reset_delta_lf_01
// bit[30]    - reset_xqd
// bit[23]    - reserved
// bit[22:16] - y_dc_delta_q
// bit[15]    - lossless_use_current_qindex_use
// bit[14]    - delta_lf_multi
// bit[13:12] - delta_lf_res
// bit[11]    - delta_if_present
// bit[10:9]  - delta_q_res
// bit[8]     - delta_q_present
// bit[7:0]   - base_qindex
#define AV1_QUANT_Y                                ((0x215b  << 2) + 0xfe320000)
// bit[31]    - reset_delta_lf_23
// bit[30:24] - v_ac_delta_q
// bit[23]    - reserved
// bit[22:16] - u_ac_delta_q
// bit[15]    - reserved
// bit[14:8]  - v_dc_delta_q
// bit[7]    - reserved
// bit[6:0]   - u_dc_delta_q
#define AV1_QUANT_C                                ((0x215c  << 2) + 0xfe320000)
// bit[31]    - coded_lossless
// bit[31]    - ref_coded_lossless
// bit[29:17]  - Reserved
// bit[16:12]  - seg_dma_last_cycle
// bit[11:8]  - daala_top_dma_last_cycle
// bit[7:0]   - current_qindex
#define AV1_DEC_PROCESS                            ((0x215d  << 2) + 0xfe320000)
// bit[31]    - disable_top_r_wrrsp_wait
// bit[30]    - enable_reg_map_r_wrrsp_wait
// bit[29:16]    - reserved
// bit[15]    - swap_seg_idx
// bit[14]    - mem_busy
// bit[13]    - start_top_init (top_init_busy when read)
// bit[12]    - seg_cache_store_load_busy (Read Only)
// bit[11]    - update_mem_wr_busy (Read Only)
// bit[10]    - no_top_swap
// bit[9]    - set_seg_idx (top_swap_pending pending when read)
// bit[8]    - clr_seg_idx (seg_idx when read)
// bit[7]    - start_seg_map_read (seg_read busy when read)
// bit[6]    - start_seg_map_write (seg_write busy when read)
// bit[5]    - start_top_read (top_read busy when read)
// bit[4]    - start_top_write (top_write busy when read)
// bit[3]    - enable_top_swap (top_swap_hold when read)
// bit[2]    - start_seg_map_init(seg_init_busy when read)
// bit[1]    - initial_left
// bit[0]    - initial_top
#define AV1_TOP_LEFT_CTL                           ((0x215e  << 2) + 0xfe320000)
#define AV1_DMA_ADDR                               ((0x215f  << 2) + 0xfe320000)
// bit[31:24] - wrrsp_count
// bit[23] - Reserved
// bit[22:16] - dma_d_count (Read) -- dma_count(Write)
// bit[15] - Reserved
// bit[14:8]  - dma_a_count (Read) -- context_offset(write)
// bit [7:6] - Reserved
// bit [5:3] - dma_id // gmc dma also share this id
// bit [2] - wrrsp_count_update
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - dma  active
#define AV1_DMA_CTRL                               ((0x2160  << 2) + 0xfe320000)
// bit[31:8] hevc_axi_status (Read Only)
// bit[31:24] - lcu_top_size (in 32Bytes Unit)
// bit[23:16] - lcu_seg_map_size (in 32Bytes Unit)
// bit[15]    - reserved
// bit[14:12] - top_dma_id
// bit[11]    - reserved
// bit[10:8]  - seg_dma_id
// bit[7] - disable_aml_axi_clk_gating
// bit[6] - output_axi_status
// bit[5] - aw_urgent_out_en
// bit[4] - ar_urgent_out_en
// bit[3:0] - arb_switch_cnt
#define AV1_DMA_SETTING                            ((0x2161  << 2) + 0xfe320000)
// av1_ref_frame_idx
// 27:24 - 6
// 22:20 - 5
// 18:16 - 4
// 14:12 - 3
// 10:8 - 2
//  6:4 - 1
//  2:0 - 0
#define AV1_REF_FRAME_IDX                          ((0x2162  << 2) + 0xfe320000)
#define AV1_TOP_W_ADDR                             ((0x2163  << 2) + 0xfe320000)
#define AV1_TOP_R_ADDR                             ((0x2164  << 2) + 0xfe320000)
#define AV1_SEG_W_ADDR                             ((0x2165  << 2) + 0xfe320000)
#define AV1_SEG_R_ADDR                             ((0x2166  << 2) + 0xfe320000)
// [31:16] -- av1_seg_r_addr_offset
// [15:0]  -- av1_seg_w_addr_offset
#define AV1_SEG_ADDR_OFFSET                        ((0x2167  << 2) + 0xfe320000)
#define RESTORATION_PARAMS                         ((0x2168  << 2) + 0xfe320000)
// 31:24 - Row 1
// 23:16 - Col 1
// 15:8 - Row 0
//  7:0 - Col 0
#define RESTORATION_CORNER_Y                       ((0x2169  << 2) + 0xfe320000)
// 31:24 - Row 1
// 23:16 - Col 1
// 15:8 - Row 0
//  7:0 - Col 0
#define RESTORATION_CORNER_C                       ((0x216a  << 2) + 0xfe320000)
// [7:0] av1_scale_enable
#define PARSER_REF_SCALE_ENBL                      ((0x216b  << 2) + 0xfe320000)
// 31    - prev_segmentation_enabled
// 30    - prev_gmc_intra
// 30:29 - Reserved
// 28:24 - prev_buf_index
// 20:16 - cur_buf_index
//   8 - skip_mode_allowed
// 7:4 - ref_frame_idx_1
// 3:0 - ref_frame_idx_0
#define AV1_SKIP_MODE_INFO                         ((0x216c  << 2) + 0xfe320000)
#define AV1_GMC_PARAM_BUFF_ADDR                    ((0x216d  << 2) + 0xfe320000)
// 31:16 - chroma
// 15: 0 - luma
#define AV1_UPSCALE_X0_QN                          ((0x216e  << 2) + 0xfe320000)
#define AV1_UPSCALE_STEP_QN                        ((0x216f  << 2) + 0xfe320000)
// write --
// 31:16 - tile_end
//     3 -- disable_no_upscale_bypass
//     2 -- status_output(For debug)
//     1 -- keep_to_ux_8
//     0 -- start
// read --
// 31:16 - previous_ux_tiler
// 15:1  - current_ux_tiler[15:1]
//    0  - busy
#define AV1_UPSCALE_INOUT                          ((0x2170  << 2) + 0xfe320000)
// bit[31:24] - av1_seg_q_en      -- Read Only
// bit[23:16] - av1_seg_q_eq_0    -- Read Only
// bit[15:8]  - av1_ref_seg_q_en      -- R/W
// bit[7:0]   - av1_ref_seg_q_eq_0    -- R/W
#define AV1_REF_SEG_INFO                           ((0x2171  << 2) + 0xfe320000)
// bit[31:16] slice_lcu_count
// bit[15:0]  slice_lcu_width
#define HEVC_SLICE_DATA_CTL                        ((0x2172  << 2) + 0xfe320000)
// bit[31:16] vvc_wp_enable_l0_chroma
// bit[15:0]  vvc_wp_enable_l0_luma
#define VVC_WP_ENABLE_L0                           ((0x2173  << 2) + 0xfe320000)
// bit[31:16] vvc_wp_enable_l1_chroma
// bit[15:0]  vvc_wp_enable_l1_luma
#define VVC_WP_ENABLE_L1                           ((0x2174  << 2) + 0xfe320000)
// bit[31:24]- HEVC SHIFT BYTE CRC value
// bit[23:0] - HEVC SHIFT BYTE CRC calculate length
#define HEVC_SHIFT_CRC                             ((0x2175  << 2) + 0xfe320000)
#define VP9_ACP_CTRL                               ((0x2176  << 2) + 0xfe320000)
// bit[31:7] reserved
// bit[6]    acp status byte: 0-idel  1-done
// bit[5]    select prob_ram ofset
// bit[4:3]  pre_fc: prev prob table index
// bit[2]    prev_kf:whether last frame is key frame
// bit[1]    cur_kf: whether cur is key or intra frame
// bit[0]    acp start crtl bit:set 1 to start process
#define PARSER_TOP_CLK_GATING_CTL                  ((0x2177  << 2) + 0xfe320000)
// bit[31:24] top_clk_gating_interface_delay_count
// bit[23:16] top_clk_gating_decode_delay_count
// bit[15:8]  top_clk_gating_stream_delay_count
// bit[7:4]   top_clk_gating_cbus_delay_count
// bit[3]     top_clk_gating_interface_no_delay
// bit[2]     top_clk_gating_decode_no_delay
// bit[1]     top_clk_gating_stream_no_delay
// bit[0]     top_clk_gating_cbus_no_delay
#define HEVC_SCATTER_CONTROL                       ((0x217e  << 2) + 0xfe320000)
// bit[31:1] - reserved
// bit[0] - scatter_enable
//
// Closing file:  hevc_parser_regs.h
//
//------------------------------------------------------------------------------
// HEVC_MPRED module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_mpred_regs.h
//
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_MPRED_CBUS_BASE = 0x02
// -----------------------------------------------
#define HEVC_MPRED_VERSION                         ((0x2200  << 2) + 0xfe320000)
//  [31:0]  reversion               default:32'h00010001
#define HEVC_MPRED_CTRL0                           ((0x2201  << 2) + 0xfe320000)
// [1:0]    slice_type[1:0]
// [2]      new_pic
// [3]      new_tile
// [4]      SliceSegment
// [5]      TMVPFlag_en
// [6]      LDCFlag
// [7]      ColFromL0Flag
// [8]      reserved
// [9]      above_en
// [10]     mv_wr_en  :collocated MV write enable: 0=no-write,1=write;default:1'b1
// [11]     mv_rd_en
// [12]     col_isIntra
// [13]     mv_linear
// [14]     LongTerm_Curr
// [15]     LongTerm_Col
// [19:16]  lcu_size_log2[3:0]
// [23:20]  cu_size_log2[3:0]
// [26:24]  plevel[2:0]
// [31:27]  mpred_ctrl0
#define HEVC_MPRED_CTRL1                           ((0x2202  << 2) + 0xfe320000)
//  [3:0]   MERGE_MAX_NUM_CANDS[3:0]
//  [7:4]   AMVP_MAX_NUM_CANDS[3:0]
//  [23:8]  reserved
//  [24]    clk_forceon
//  [31:25] reserved
#define HEVC_MPRED_INT_EN                          ((0x2203  << 2) + 0xfe320000)
//  [0]     mpred_int_enable
//  [1]     mpred_int_amrisc_level
//  [2]     mpred_int_cpu_level
//  [3]     slice_done_int_amrisc_enable
//  [4]     slice_done_int_cpu_enable
//  [15]    disable_mpred_int_clock_gating
#define HEVC_MPRED_INT_STATUS                      ((0x2204  << 2) + 0xfe320000)
//  [0]     slice_done IRQ
//  [31]    write "1"=slice start(self clear,read always return "0")
#define HEVC_MPRED_PIC_SIZE                        ((0x2205  << 2) + 0xfe320000)
//  [15:0]  pic_width[15:0]
//  [31:16] pic_height[15:0]
#define HEVC_MPRED_PIC_SIZE_LCU                    ((0x2206  << 2) + 0xfe320000)
//  [15:0]  lcu_x_num_1[15:0]   (=lcu_x_total-1)
//  [31:16] lcu_y_num_1[15:0]   (=lcu_y_total-1)
#define HEVC_MPRED_TILE_START                      ((0x2207  << 2) + 0xfe320000)
//  [15:0]  tile_start_lcu_x[15:0]
//  [31:16] tile_start_lcu_y[15:0]
#define HEVC_MPRED_TILE_SIZE_LCU                   ((0x2208  << 2) + 0xfe320000)
//  [15:0]  tile_width_lcu[15:0]
//  [31:16] tile_height_lcu[15:0]
#define HEVC_MPRED_REF_NUM                         ((0x2209  << 2) + 0xfe320000)
//  if vvc
//  [4:0]   refNum_L0[4:0]
//  [9:5]   refNum_L1[4:0]
//  [10]    use_affine
//  else
//  [4:0]   refNum_L0[4:0]
//  [12:8]  refNum_L1[4:0]
//  endif
//  [15:13] h265_merge_fix
//  [31:16] clk gate force on
#define HEVC_MPRED_LT_REF                          ((0x220a  << 2) + 0xfe320000)
//  [00]    LongTerm_L0_Ref00
//  [01]    LongTerm_L0_Ref01
//  ......
//  [15]    LongTerm_L0_Ref15
//  [16]    LongTerm_L1_Ref00
//  [17]    LongTerm_L1_Ref01
//  ......
//  [31]    LongTerm_L1_Ref15
#define HEVC_MPRED_LT_COLREF                       ((0x220b  << 2) + 0xfe320000)
//  [00]    LongTerm_Col_L0_Ref00
//  [01]    LongTerm_Col_L0_Ref01
//  ......
//  [15]    LongTerm_Col_L0_Ref15
//  [16]    LongTerm_Col_L1_Ref00
//  [17]    LongTerm_Col_L1_Ref01
//  ......
//  [31]    LongTerm_Col_L1_Ref15
#define HEVC_MPRED_REF_EN_L0                       ((0x220c  << 2) + 0xfe320000)
//  [00]    L0_ref00_en
//  [01]    L0_ref01_en
//  ......
//  [15]    L0_ref15_en
#define HEVC_MPRED_REF_EN_L1                       ((0x220d  << 2) + 0xfe320000)
//  [00]    L1_ref00_en
//  [01]    L1_ref01_en
//  ......
//  [15]    L1_ref15_en
#define HEVC_MPRED_COLREF_EN_L0                    ((0x220e  << 2) + 0xfe320000)
//  [00]    COL_L0_ref00_en
//  [01]    COL_L0_ref01_en
//  ......
//  [15]    COL_L0_ref15_en
#define HEVC_MPRED_COLREF_EN_L1                    ((0x220f  << 2) + 0xfe320000)
//  [00]    COL_L1_ref00_en
//  [01]    COL_L1_ref01_en
//  ......
//  [15]    COL_L1_ref15_en
#define HEVC_MPRED_AXI_WCTRL                       ((0x2210  << 2) + 0xfe320000)
//  [11:8]  aw_id_set[3:0]
#define HEVC_MPRED_AXI_RCTRL                       ((0x2211  << 2) + 0xfe320000)
//  [11:8]  ar_id_set[3:0]
#define HEVC_MPRED_ABV_START_ADDR                  ((0x2212  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_WR_START_ADDR                ((0x2213  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RD_START_ADDR                ((0x2214  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_WPTR                         ((0x2215  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RPTR                         ((0x2216  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_WR_ROW_JUMP                  ((0x2217  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RD_ROW_JUMP                  ((0x2218  << 2) + 0xfe320000)
#define HEVC_MPRED_CURR_LCU                        ((0x2219  << 2) + 0xfe320000)
#define HEVC_MPRED_ABV_WPTR                        ((0x221a  << 2) + 0xfe320000)
#define HEVC_MPRED_ABV_RPTR                        ((0x221b  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL2                           ((0x221c  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL3                           ((0x221d  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_WLCUY                        ((0x221e  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RLCUY                        ((0x221f  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF00_POC                    ((0x2220  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF01_POC                    ((0x2221  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF02_POC                    ((0x2222  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF03_POC                    ((0x2223  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF04_POC                    ((0x2224  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF05_POC                    ((0x2225  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF06_POC                    ((0x2226  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF07_POC                    ((0x2227  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF08_POC                    ((0x2228  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF09_POC                    ((0x2229  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF10_POC                    ((0x222a  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF11_POC                    ((0x222b  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF12_POC                    ((0x222c  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF13_POC                    ((0x222d  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF14_POC                    ((0x222e  << 2) + 0xfe320000)
#define HEVC_MPRED_L0_REF15_POC                    ((0x222f  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF00_POC                    ((0x2230  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF01_POC                    ((0x2231  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF02_POC                    ((0x2232  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF03_POC                    ((0x2233  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF04_POC                    ((0x2234  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF05_POC                    ((0x2235  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF06_POC                    ((0x2236  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF07_POC                    ((0x2237  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF08_POC                    ((0x2238  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF09_POC                    ((0x2239  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF10_POC                    ((0x223a  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF11_POC                    ((0x223b  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF12_POC                    ((0x223c  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF13_POC                    ((0x223d  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF14_POC                    ((0x223e  << 2) + 0xfe320000)
#define HEVC_MPRED_L1_REF15_POC                    ((0x223f  << 2) + 0xfe320000)
#define HEVC_MPRED_PIC_SIZE_EXT                    ((0x2240  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_MODE0                       ((0x2241  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_MODE1                       ((0x2242  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG2_MODE                       ((0x2243  << 2) + 0xfe320000)
#define HEVC_MPRED_IMP_CMD0                        ((0x2244  << 2) + 0xfe320000)
#define HEVC_MPRED_IMP_CMD1                        ((0x2245  << 2) + 0xfe320000)
#define HEVC_MPRED_IMP_CMD2                        ((0x2246  << 2) + 0xfe320000)
#define HEVC_MPRED_IMP_CMD3                        ((0x2247  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG2_DATA_0                     ((0x2248  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG2_DATA_1                     ((0x2249  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG2_DATA_2                     ((0x224a  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG2_DATA_3                     ((0x224b  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL4                           ((0x224c  << 2) + 0xfe320000)
//  [0]     above intermedia data compress: 0=no-compress,1=compress;default:1'b0
//  [1]     collocated MV intermedia data compress: 0=no-compress,1=compress;default:1'b0
//  [2]     vp9_mode,0=hevc_mode,1=vp9_mode,default=0
//  [6]     vp9_use_prev_frame_mvs  0=not allow vp9_use_prev_frame_mvs,1=allow vp9_use_prev_frame_mvs,default=0
//  [8]     vp9_not_allow_hp    0=vp9_allow_hp,1=vp9_not_allow_hp,default=0
//  [9]     vp9_is_compound     0=vp9_is_not_compound,1=vp9_is_compound,default=0
//  [12]    vp9_ref_sign_bias[1]        ref1(last) ref_sign_bias, default=0
//  [13]    vp9_ref_sign_bias[2]        ref2(golden) ref_sign_bias,default=0
//  [14]    vp9_ref_sign_bias[3]        ref3(altref) ref_sign_bias,default=0
//  [24]    avs2 mode
//  [25]    av1 mode
//  [26]    avs3 mode
//  [27]    vvc mode
#define HEVC_MPRED_CTRL5                           ((0x224d  << 2) + 0xfe320000)
//  [15:0]  idle thread
//  [23:16] min_cu_width
//  [31:24] min_cu_height
#define HEVC_MPRED_POC24_CTRL0                     ((0x224e  << 2) + 0xfe320000)
#define HEVC_MPRED_POC24_CTRL1                     ((0x224f  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_0                      ((0x2250  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_1                      ((0x2251  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_2                      ((0x2252  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_3                      ((0x2253  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_4                      ((0x2254  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_5                      ((0x2255  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_6                      ((0x2256  << 2) + 0xfe320000)
#define HEVC_MPRED_DBG_DATA_7                      ((0x2257  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL6                           ((0x2258  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL7                           ((0x2259  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL8                           ((0x225a  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL9                           ((0x225b  << 2) + 0xfe320000)
// [24]  sub_treat_as_pic
#define HEVC_MPRED_CTRL10                          ((0x225e  << 2) + 0xfe320000)
#define HEVC_MPRED_CTRL11                          ((0x225f  << 2) + 0xfe320000)
// [5:4] abv_prefix
// [3:2] col_prefix
// [1:0] cm_ptr_prefix
#define HEVC_MPRED_MCR_CNT_CTL                     ((0x225c  << 2) + 0xfe320000)
// [3:0] mcr_cnt_rd_ptr
// [7:4] mcr_cnt_extend_pixel_w -- default : 7
// [11:8] mcr_cnt_extend_pixel_h -- default : 7
// [14:12] - Reserved
// [15]  mcr_cnt_clear
#define HEVC_MPRED_MCR_CNT_DATA                    ((0x225d  << 2) + 0xfe320000)
// read only
#define HEVC_MPRED_CUR_POC                         ((0x2260  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_POC                         ((0x2261  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RD_END_ADDR                  ((0x2262  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RPTR_1                       ((0x2263  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RPTR_2                       ((0x2264  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RLCUY_1                      ((0x2265  << 2) + 0xfe320000)
#define HEVC_MPRED_MV_RLCUY_2                      ((0x2266  << 2) + 0xfe320000)
#define HEVC_MPRED_SHADOWMODE_CNTL                 ((0x2267  << 2) + 0xfe320000)
// [0]      -- shadow_mode_enbl
// [3:1]    -- reserved
// [4]      -- shadow_armed
// [31:5]   -- reserved
//
// registers need shadowed
//   HEVC_MPRED_TILE_SIZE_LCU
//   HEVC_MPRED_TILE_START
#define HEVC_MPRED_SUBPIC_START                    ((0x2268  << 2) + 0xfe320000)
// [11: 0]  subpic x start in lcu
// [23:12]  subpic y start in lcu
// [25]     subpic treated as pic
#define HEVC_MPRED_SUBPIC_SIZE                     ((0x2269  << 2) + 0xfe320000)
// [11: 0]  subpic x size in lcu m1
// [23:12]  subpic y size in lcu m1
#define HEVC_MPRED_COL_REF_CANVAS_00_POC           ((0x226a  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_01_POC           ((0x226b  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_02_POC           ((0x226c  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_03_POC           ((0x226d  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_04_POC           ((0x226e  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_05_POC           ((0x226f  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_06_POC           ((0x2270  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_07_POC           ((0x2271  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_08_POC           ((0x2272  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_09_POC           ((0x2273  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_10_POC           ((0x2274  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_11_POC           ((0x2275  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_12_POC           ((0x2276  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_13_POC           ((0x2277  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_14_POC           ((0x2278  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_15_POC           ((0x2279  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_16_POC           ((0x227a  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_17_POC           ((0x227b  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_18_POC           ((0x227c  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_19_POC           ((0x227d  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_20_POC           ((0x227e  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_21_POC           ((0x227f  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_22_POC           ((0x2280  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_23_POC           ((0x2281  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_24_POC           ((0x2282  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_25_POC           ((0x2283  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_26_POC           ((0x2284  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_27_POC           ((0x2285  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_28_POC           ((0x2286  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_29_POC           ((0x2287  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_30_POC           ((0x2288  << 2) + 0xfe320000)
#define HEVC_MPRED_COL_REF_CANVAS_LT               ((0x2289  << 2) + 0xfe320000)
#define HEVC_MPRED_SLICE_START                     ((0x228a  << 2) + 0xfe320000)
// [11: 0] slice start x in lcu
// [23:12] slice start y in lcu
// [31   ] slice in tile
#define HEVC_MPRED_SLICE_SIZE                      ((0x228b  << 2) + 0xfe320000)
// [11: 0] slice size x m1 in lcu
// [23:12] slice size y m1 in lcu
#define HEVC_MPRED_CRC_CTL                         ((0x228c  << 2) + 0xfe320000)
// [2:0]   crc clear index
// [5:3]   crc read data index
// [16 ]   crc clear
#define HEVC_MPRED_CRC_DATA                        ((0x228d  << 2) + 0xfe320000)
//
// Closing file:  hevc_mpred_regs.h
//
//------------------------------------------------------------------------------
// HEVC_IPP and dual core IPP1 module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_ipp_regs.h
//
// John A. Thodiyil
// Register map for intra/inter/pcm pixel-prediction/reconstruction + MCRCC + DECOMP
// August 14th, 2013
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_IPP_CBUS_BASE = 0x04
// -----------------------------------------------
//`define DOS_HEVC_IPP_CBUS_BASE_DBE1         8'h09
#define HEVCD_IPP_TOP_CNTL                         ((0x2400  << 2) + 0xfe320000)
// [0]      -- software reset ipp and mpp
// [1]      -- enable ipp
// [2]      -- reserved
// [5:3]    -- codec[2:0] 000:hevc 010:vp9 100:avs2 110:av1 001:avs3 011:VVC
// [6]      -- intra_only_frame
// [7]      -- oslice_flush_enable -- needed for dual core for AV1 special Tile
// [30:8]   -- reserved
// [31]     -- mcr_intrabc_stall_disable
#define HEVCD_IPP_TOP_STATUS                       ((0x2401  << 2) + 0xfe320000)
// [0]      -- ready for next tile/frame
// [1]      -- ready for next ctb
// [2]      -- ready for next slice
// [3]      -- reserved
// [4]      -- ipp_axi_rd_idle
// [5]      -- ipp_axi_wr_idle
// [6]      -- mpp_axi_rd_idle
// [31:7]   -- reserved
#define HEVCD_IPP_TOP_FRMCONFIG                    ((0x2402  << 2) + 0xfe320000)
// [14:0]   -- frame width in luma pixels
// [30:16]  -- frame height in luma pixels
#define HEVCD_IPP_TOP_TILECONFIG1                  ((0x2403  << 2) + 0xfe320000)
// [11:0]   -- tile_width_in_lcu
// [27:16]  -- tile_height_in_lcu
#define HEVCD_IPP_TOP_TILECONFIG2                  ((0x2404  << 2) + 0xfe320000)
// [11:0]   -- tile_offset_x_in_lcu
// [27:16]  -- tile_offset_y_in_lcu
#define HEVCD_IPP_TOP_TILECONFIG3                  ((0x2405  << 2) + 0xfe320000)
// [0]      -- tiles_enabled_flag
// [31:1]   -- reserved
#define HEVCD_IPP_TOP_LCUCONFIG                    ((0x2406  << 2) + 0xfe320000)
// [7:0]    -- lcu size in pixels
#define HEVCD_IPP_TOP_FRMCTL                       ((0x2407  << 2) + 0xfe320000)
// [x]      -- start ipp tile decode
#define HEVCD_IPP_CONFIG                           ((0x2408  << 2) + 0xfe320000)
// [0]      -- ipp_strong_intra_smoothing_enable_flag
// [1]      -- cfg_ipp_constrained_intra_pred_flag
// [31:2]   -- reserved
#define HEVCD_IPP_LINEBUFF_BASE                    ((0x2409  << 2) + 0xfe320000)
// [31:14]  -- intra-prediction line-buffer 16KByte axi address
//             [single-core:wr/rd multi-core:wr]
// [13:0]   -- reserved
#define HEVCD_IPP_INTR_MASK                        ((0x240a  << 2) + 0xfe320000)
// [0]      -- tile/frame ready
// [1]      -- ctb ready
// [2]      -- slice ready
// [31:3]   -- reserved
#define HEVCD_IPP_AXIIF_CONFIG                     ((0x240b  << 2) + 0xfe320000)
// [3:0]    -- little_endian
// [5:4]    -- address_format 00:linear 01:32x32 10:64x32
// [7:6]    -- reserved
// [9:8]    -- Linear_LineAlignment 00:16byte 01:32byte 10:64byte
// [11:10]  -- reserved
// [12]     -- CbCr_byte_swap
// [31:13]  -- reserved
#define HEVCD_IPP_BITDEPTH_CONFIG                  ((0x240c  << 2) + 0xfe320000)
// [1:0]    -- bit_depth_int_luma   00:8 01:9 10:10
// [3:2]    -- bit_depth_int_chroma 00:8 01:9 10:10
// [5:4]    -- bit_depth_ext_luma   00:8 01:9 10:10
// [7:6]    -- bit_depth_ext_chroma 00:8 01:9 10:10
// [31:8]   -- reserved
#define HEVCD_IPP_RTL_CONFIG                       ((0x240d  << 2) + 0xfe320000)
// [0]      -- HEVC_ENABLE
// [1]      -- VP9_ENABLE
// [2]      -- AVS2_ENABLE
// [3]      -- VDEC_MCR_IF_ENABLE
// [31:12]  -- reserved
#define HEVCD_IPP_SHADOWMODE_CNTL                  ((0x240e  << 2) + 0xfe320000)
// [0]      -- shadow_mode_enbl
// [3:1]    -- reserved
// [4]      -- shadow_armed
// [30:5]   -- reserved
// [31]     -- shadow_mode 0:tile_mode 1:slice_mode
//
// registers need shadowed
//   HEVCD_IPP_TOP_TILECONFIG1
//   HEVCD_IPP_TOP_TILECONFIG2
//`define     HEVCD_IPP_AUTOSWIMP_CONFIG              8'h10
// [0]      -- autoswimp_enable
// [31:1]   -- reserved
//`define     HEVCD_IPP_AUTOSWIMP_STATUS              8'h11
// [0]      -- autoswimp_rdy
// [31:1]   -- reserved
//`define     HEVCD_IPP_AUTOSWIMP_CTRL0               8'h12
// [7:0]    -- autoswimp_refid
// [8]      -- autoswimp_reflist
// [30:9]   -- reserved
//`define     HEVCD_IPP_AUTOSWIMP_CTRL1               8'h13
// [15:0]   -- autoswimp_mvx
// [31:16]  -- autoswimp_mvy
//`define     HEVCD_IPP_AUTOSWIMP_CTRL2               8'h14
// [10:0]   -- autoswimp_ctb_start_x
// [15:11]  -- reserved
// [26:16]  -- autoswimp_ctb_start_y
// [31:27]  -- reserved
//`define     HEVCD_IPP_AUTOSWIMP_CTRL3               8'h15
// [10:0]   -- autoswimp_ctb_width
// [15:11]  -- reserved
// [26:16]  -- autoswimp_ctb_height
// [31:27]  -- reserved
//          -- starts autoswimp hw if ready on writing
//          -- this register
#define HEVCD_IPP_AXIADDR_PREFIX                   ((0x2418  << 2) + 0xfe320000)
// [1:0]    -- intra-prediction line-buffer prefix
// [3:2]    -- reserved
// [5:4]    -- nv21-data-buffer prefix
// [7:6]    -- reserved
// [9:8]    -- compress-header-buffer prefix
// [11:9]   -- reserved
// [31:12]  -- reserved
#define AV1D_IPP_DIR_CFG                           ((0x2419  << 2) + 0xfe320000)
// [0]      -- edge_filter_enable
// [31:1]   -- reserved
#define HEVCD_IPP_DYNCLKGATE_CONFIG                ((0x2420  << 2) + 0xfe320000)
// [0]      -- mpp_wpredict_clkgate_disbl
// [1]      -- mpp_ref_fetch_clkgate_disbl
// [2]      -- mpp_interpol_top_clkgate_disbl
// [3]      -- mpp_4x4mcr_clkgate_disbl
// [4]      -- mpp_ref_pack_clkgate_disbl
// [5]      -- mpp_mdec_if_clkgate_disbl
// [7:6]    -- reserved
// [8]      -- ipp_res_fetch_clkgate_disbl
// [9]      -- ipp_iqitIf_clkgate_disbl
// [10]     -- ipp_dblkCmdIf_clkgate_disbl
// [11]     -- ipp_dblkIf_clkgate_disbl
// [12]     -- ipp_cntl_clkgate_disbl
// [13]     -- ipp_nsamples_proc_clkgate_disbl
// [14]     -- ipp_refroute_clkgate_disbl
// [15]     -- ipp_spread_clkgate_disbl
// [16]     -- ipp_reg_clkgate_disbl
// [17]     -- ipp_recon_clkgate_disbl
// [19:18]  -- reserved
// [20]     -- decomp_cntl_clkgate_disbl
// [21]     -- decomp_axiIf_clkgate_disbl
// [22]     -- decomp_dcache_clkgate_disbl
// [23]     -- decomp_hcache_clkgate_disbl
// [24]     -- decomp_gearup_clkgate_disbl
// [25]     -- decomp_cores_clkgate_disbl
// [26]     -- decomp_rdroute_clkgate_disbl
// [27]     -- reserved
// [28]     -- master_decomp_clkgate_disbl
// [29]     -- master_mpp_clkgate_disbl
// [30]     -- master_ipp_clkgate_disbl
// [31]     -- master_ipp_mpp_decomp_clkgate_disbl
#define HEVCD_IPP_DYNCLKGATE_STATUS                ((0x2421  << 2) + 0xfe320000)
// [0]      -- mpp_wpredict_clkgate
// [1]      -- mpp_ref_fetch_clkgate
// [2]      -- mpp_interpol_top_clkgate
// [3]      -- mpp_4x4mcr_clkgate
// [4]      -- mpp_ref_pack_clkgate
// [5]      -- mpp_mdec_if_clkgate
// [7:6]    -- reserved
// [8]      -- ipp_res_fetch_clkgate
// [9]      -- ipp_iqitIf_clkgate
// [10]     -- ipp_dblkCmdIf_clkgate
// [11]     -- ipp_dblkIf_clkgate
// [12]     -- ipp_cntl_clkgate
// [13]     -- ipp_nsamples_proc_clkgate
// [14]     -- ipp_refroute_clkgate
// [15]     -- ipp_spread_clkgate
// [16]     -- ipp_reg_clkgate
// [17]     -- ipp_recon_clkgate
// [19:18]  -- reserved
// [20]     -- decomp_cntl_clkgate
// [21]     -- decomp_axiIf_clkgate
// [22]     -- decomp_dcache_clkgate
// [23]     -- decomp_hcache_clkgate
// [24]     -- decomp_gearup_clkgate
// [25]     -- decomp_cores_clkgate
// [26]     -- decomp_rdroute_clkgate
// [27]     -- reserved
// [30:28]  -- reserved
// [31]     -- mcrcc_axi_clkgate
//
#define HEVCD_MPP_DYNCLKGATE_CONFIG                ((0x2422  << 2) + 0xfe320000)
// [0]      -- mpp_regfifo_clkgate_disbl
// [1]      -- mpp_av1_compound_clkgate_disbl
// [2]      -- mpp_interintra_buff_clkgate_disbl
// [3]      -- mpp_gpm_mvcal_clkgate_disbl
// [4]      -- mpp_comv_data_clkgate_disbl
// [5]      -- mpp_comv_wr_clkgate_disbl
// [6]      -- mpp_merge_split_clkgate_disbl
// [7]      -- mpp_prof_clkgate_disbl
// [8]      -- mpp_wrap_data_pipe_clkgate_disbl
// [29]     -- decomp_top_if_clkgate_disbl
// [30]     -- mcrcc_cache_clkgate_disbl
// [31]     -- mcr_top_clkgate_disbl
#define HEVCD_MPP_DYNCLKGATE_STATUS                ((0x2423  << 2) + 0xfe320000)
// [0]      -- mpp_regfifo_clkgate
// [1]      -- mpp_av1_compound_clkgate
// [2]      -- mpp_interintra_buff_clkgate
// [3]      -- mpp_gpm_mvcal_clkgate
// [4]      -- mpp_comv_data_clkgate
// [5]      -- mpp_comv_wr_clkgate
// [6]      -- mpp_merge_split_clkgate
// [7]      -- mpp_prof_clkgate
// [8]      -- mpp_wrap_data_pipe_clkgate
// [29]     -- decomp_top_if_clkgate_clkgate
// [30]     -- mcrcc_cache_clkgate_clkgate
// [31]     -- mcr_top_clkgate_clkgate
#define HEVCD_IPP_DBG_SEL                          ((0x2430  << 2) + 0xfe320000)
// [3:0]    -- module_level_sel
// [7:4]    -- mpp_ipp_top_level
// [8]      -- ipp_sel
// [31:9]   -- reserved
#define HEVCD_IPP_DBG_DATA                         ((0x2431  << 2) + 0xfe320000)
// [31:0]   -- Debug information
#define HEVCD_IPP_LMCS_DELTA_CW_INDEX              ((0x2432  << 2) + 0xfe320000)
// [4:0]    -- cfg_lmcs_delta_cw_index
#define HEVCD_IPP_LMCS_DELTA_CW_DATA               ((0x2433  << 2) + 0xfe320000)
// [15:0]   -- cfg_lmcs_delta_cw[cfg_lmcs_delta_cw_index]
#define HEVCD_IPP_LMCS_DELTA_CRS                   ((0x2434  << 2) + 0xfe320000)
// [3:0]    -- cfg_lmcs_delta_crs
#define HEVCD_IPP_VVC_CTL                          ((0x2435  << 2) + 0xfe320000)
#define HEVCD_IPP_CRC_CTL                          ((0x2436  << 2) + 0xfe320000)
#define HEVCD_IPP_CRC_VAL                          ((0x2437  << 2) + 0xfe320000)
#define HEVCD_MC_FLD_ARB_DYNCLKGATE_CONFIG         ((0x2438  << 2) + 0xfe320000)
//////////////////////////////////////////////////////////////////////////////
///// MPP Registers                                       ////////////////////
//////////////////////////////////////////////////////////////////////////////
// Canvas Anchor to Axi-Address translation table
#define HEVCD_MPP_ANC2AXI_TBL_CONF_ADDR            ((0x2460  << 2) + 0xfe320000)
// [0]      -- anc2axi canvas address translation table switch 0:sw 1:hw
// [1]      -- access type 1:wr 0:rd
// [2]      -- auto index increment
// [7:3]    -- reserved
// [15:8]   -- start index
// [31:16]  -- reserved
#define HEVCD_MPP_ANC2AXI_TBL_DATA                 ((0x2464  << 2) + 0xfe320000)
// [26:0]   -- anc2axi address r/w  32byte aligned
// [31:27]  -- reserved
#define HEVCD_MPP_WEIGHTPRED_CNTL_ADDR             ((0x247b  << 2) + 0xfe320000)
// [0]      -- weighted_pred_flag
#define HEVCD_MPP_L0_WEIGHT_FLAG_ADDR              ((0x247c  << 2) + 0xfe320000)
// [15:0]   -- luma_weght_flag0[15:0], indexed by refidx0
// [31:16]  -- chroma_weght_flag0[15:0], indexed by refidx0
// NOTE: For VVC, refidx0 is on MSB
#define HEVCD_MPP_L1_WEIGHT_FLAG_ADDR              ((0x247d  << 2) + 0xfe320000)
// [15:0]   -- luma_weght_flag1[15:0], indexed by refidx1
// [31:16]  -- chroma_weght_flag1[15:0], indexed by refidx1
// NOTE: For VVC, refidx0 is on MSB
#define HEVCD_MPP_YLOG2WGHTDENOM_ADDR              ((0x247e  << 2) + 0xfe320000)
// [3:0]    -- luma_log2_weight_denom
#define HEVCD_MPP_DELTACLOG2WGHTDENOM_ADDR         ((0x247f  << 2) + 0xfe320000)
// [4:0]    -- delta_chroma_log2_weight_denom
#define HEVCD_MPP_WEIGHT_ADDR                      ((0x2480  << 2) + 0xfe320000)
// [5:0]    -- weight_rw_addr
// [0]      -- DELTA_WEIGHT0
// [1]      -- OFFSET0
// [2]      -- DELTA_WEIGHT1
// [3]      -- OFFSET1
// ......
// [62]     -- DELTA_WEIGHT31
// [63]     -- OFFSET31
#define HEVCD_MPP_WEIGHT_DATA                      ((0x2481  << 2) + 0xfe320000)
// For DELTA_WEIGHT :
// [7:0]    -- delta_y_weight for refidx0:0
// [15:8]   -- delta_cb_weight for refidx0:0
// [23:16]  -- delta_cr_weight for refidx0:0
// For OFFSET :
// [7:0]    -- luma_offset for refidx0:0
// [17:8]   -- delta_cb_offset for refidx0:0
// [27:18]  -- delta_cr_offset for refidx0:0
// VVC does NOT need to config HEVCD_MPP_WEIGHT_ADDR
// [31]     -- refList0/1
// [25:24]  -- Y/Cb/Cr
// [23:20]  -- refIdx
// [17:8]   -- chroma_delta_offset(10bit) or luma_offset(8bit)
// [7:0]    -- delta_weight
// ID to Anchor-Canvas-Address table
// [31:13]  reserved
// [12:8]   access_index
// [7:2]    reserved
// [1]      auto_inc_read
// [0]      auto_inc_write
#define HEVCD_MPP_ANC_CANVAS_ACCCONFIG_ADDR        ((0x24c0  << 2) + 0xfe320000)
// Id[4:0]  --> {orderhint[7:0],AnchorAddrCr[7:0],AnchorAddrCb[7:0],AnchorAddrY[7:0]}
#define HEVCD_MPP_ANC_CANVAS_DATA_ADDR             ((0x24c1  << 2) + 0xfe320000)
// [0]       -- decomp_nocompress
// [1]       -- decomp_dcache_bypass
// [2]       -- reserved
// [3]       -- decomp_smem_bdepth888
// [4]       -- decomp_paged_mem_mode
// [15:5]    -- reserved
// [18:16]   -- decomp_cbcr_endian
// [19]      -- reserved
// [23:20]   -- decomp_y_endian
// [27:24]   -- is_p01x_mode   //0001:P010  0010:P012  0100:P014  1000:P016
// [28]      -- P010_byte_swap
// [30:29]   -- reserved
// [31]      -- decomp_axif_lbmode888
#define HEVCD_MPP_DECOMP_CTL1                      ((0x24c2  << 2) + 0xfe320000)
// [23:0]    -- header1_offset : 32byte address from canvas base
// [31:24]   -- reserved
#define HEVCD_MPP_DECOMP_CTL2                      ((0x24c3  << 2) + 0xfe320000)
// [9:0]     -- decomp_default_Y
// [19:10]   -- decomp_default_Cb
// [29:20]   -- decomp_default_Cr
// [31:30]   -- bitdepth_sel 00:8bit 01:9bit 10:10bit
#define HEVCD_MPP_DECOMP_CTL3                      ((0x24c4  << 2) + 0xfe320000)
// HEVCD_MPP_DECOMP_PERFMON_CTL
// [0]      percount_reset
// [3:1]    perfcount_sel
// [31:4]   reserved
// {1'b0,perfcount_sel[1:0]}    perfcount
//     0                        raw_hcache_cnt
//     1                        hit_hcache_cnt
//     2                        raw_dcache_cnt
//     3                        hit_dcache_cnt
// {1'b1,perfcount_sel[1:0]}    perfcount
//     0                        fast_num_compburst
//     1                        slow_num_compburst
//     2,3                      raw_num_ncompburst
#define HEVCD_MPP_DECOMP_PERFMON_CTL               ((0x24c5  << 2) + 0xfe320000)
// HEVCD_MPP_DECOMP_PERFMON_DATA
// [31:0]   percount_data
#define HEVCD_MPP_DECOMP_PERFMON_DATA              ((0x24c6  << 2) + 0xfe320000)
// HEVCD_MPP_DECOMP_AXIURG_CTL
// [1:0]      -- decomp_hdrurg  00:Normal 01:Urgent 10:SuperUrgent
// [2]        -- decomp_fpathurg_en 1->Urgent if below lo_thresh
// [3]        -- decomp_spathurg_en 1->Urgent if below lo_thresh
// [10:4]     -- decomp_fpathurg_lothresh [32byte steps : max 96]
// [17:11]    -- decomp_fpathurg_hithresh [32byte steps : max 96]
// [24:18]    -- decomp_spathurg_lothresh [32byte steps : max 64]
// [31:25]    -- decomp_spathurg_hithresh [32byte steps : max 64]
#define HEVCD_MPP_DECOMP_AXIURG_CTL                ((0x24c7  << 2) + 0xfe320000)
// HEVCD_MPP_VDEC_MCR_CTL
// [0]        -- mcr_mdec_mode : 1:mcr fetch used by vdec:mdec
// [3:1]      -- reserved
// [4]        -- mcr_mdec_8byte_endianness : 1:big 0:little
// [31:5]     -- reserved
#define HEVCD_MPP_VDEC_MCR_CTL                     ((0x24c8  << 2) + 0xfe320000)
//////////////////////////////////////////////////////////////////////////////
///// MCRCC_AXI Registers                                 ////////////////////
//////////////////////////////////////////////////////////////////////////////
// HEVCD_MCRCC_CTL1
// 31:12 <reserved[20:0]>
// 11:10 <cfg_anc11_tb>                           // 01: top 10:bot 11:frame
// 9:8   <cfg_anc10_tb>
// 7:6   <cfg_anc01_tb>
// 5:4   <cfg_anc00_tb>
// 3     <cfg_clkgate_disbl>
// 2     <cfg_field_pic>                           // not used for hevc
// 1     <sw_rst>
// 0     <bypass_en>
#define HEVCD_MCRCC_CTL1                           ((0x24f0  << 2) + 0xfe320000)
// HEVCD_MCRCC_CTL2
// 31:24    <cfg_cache_anc01_c[7:0]>
// 23:16    <cfg_cache_anc01_y[7:0]>
// 15:8     <cfg_cache_anc00_c[7:0]>
// 7:0      <cfg_cache_anc00_y[7:0]>
#define HEVCD_MCRCC_CTL2                           ((0x24f1  << 2) + 0xfe320000)
// HEVCD_MCRCC_CTL3
// 31:24    <cfg_cache_anc11_c[7:0]>
// 23:16    <cfg_cache_anc11_y[7:0]>
// 15:8     <cfg_cache_anc10_c[7:0]>
// 7:0      <cfg_cache_anc10_y[7:0]>
#define HEVCD_MCRCC_CTL3                           ((0x24f2  << 2) + 0xfe320000)
// HEVCD_MCRCC_PERFMON_CTL
// [0]      percount_reset
// [3:1]    perfcount_sel
// [31:4]   reserved
// perfcount_sel[2:0]     perfcount
//     0                  raw_mcr_cnt
//     1                  hit_mcr_cnt
//     2                  byp_mcr_cnt_nchoutwin
//     3                  byp_mcr_cnt_nchcanv
//     4                  miss_mcr_cnt_0
//     5                  miss_mcr_cnt_1
//     6                  hit_mcr_cnt_0
//     7                  hit_mcr_cnt_1
#define HEVCD_MCRCC_PERFMON_CTL                    ((0x24f3  << 2) + 0xfe320000)
// HEVCD_MCRCC_PERFMON_DATA
// [31:0]   percount_data
#define HEVCD_MCRCC_PERFMON_DATA                   ((0x24f4  << 2) + 0xfe320000)
// HEVCD_MCRCC_STALL_ADJUST
// [2:0]    datapath_lcu16_delay
//          xx1         64 lcu16 or tilestart_y
//          x10        128 lcu16 or tilestart_y
//          100        256 lcu16 or tilestart_y
//          else       no adjust
#define HEVCD_MCRCC_STALL_ADJUST                   ((0x24f5  << 2) + 0xfe320000)
// HEVCD_MCR_VDEC_CFG
// [2]      fld_pad
// [21:20]  fld_pad_mode
// other    reserved
#define HEVCD_MCR_VDEC_CFG                         ((0x24f6  << 2) + 0xfe320000)
//////////////////////////////////////////////////////////////////////////////
///// VP9 Decoder Registers                               ////////////////////
//////////////////////////////////////////////////////////////////////////////
// scale_xy :: REF_SCALE_SHIFT = 14
    // VP9 :: (other_size << REF_SCALE_SHIFT) / this_size
    // AV1 :: ((other_size << REF_SCALE_SHIFT) + this_size / 2) / this_size
// VP9D_MPP_INTERPOL_CFG0
// [2:0]    VP9 MC Interpolation type
            // 0-3:perframe type 4:per partition type
// [3]      reserved
// [4]      V99 MV precision
            // 1:high precision else  mv=mv*2
// [31:5]   reserved
#define VP9D_MPP_INTERPOL_CFG0                     ((0x2440  << 2) + 0xfe320000)
// VP9D_MPP_REF_SCALE_ENBL
// [7:0]    VP9 MC reference scaled info                                          // -> VVC_MPP_REF_SCALE_ENBL
// [15:8]   VP9 MC reference scaled dir 0:Dwn 1:Up                                // [15:0]    List0 ref0_ref15 is scaled
// [31:16]  reserved                                                              // [31:16]   List1 ref0~ref15 is scaled
#define VP9D_MPP_REF_SCALE_ENBL                    ((0x2441  << 2) + 0xfe320000)
// VP9D_MPP_REFINFO_TBL_ACCCONFIG
// [1:0]    reserved
// [2]      auto_inc_index/field
// [5:3]    reference index   0:last 1:golden 2:altref[vp9] .... 6:altref[av1]
// [8:6]    info field 0:<ref_width[14:0]> 1:<ref_height[14:0]>
            //         2:<scale_x[26:0]  3:<scale_y[26:0]>
            //         4:<decomp_header1_offset[23:0]> -- 32byte aligned
// [31:9]   reserved
#define VP9D_MPP_REFINFO_TBL_ACCCONFIG             ((0x2442  << 2) + 0xfe320000)
// VP9D_MPP_REFINFO_DATA
// [n:0]    refinfo_tbl[index]field]  wr_data/rd_data
#define VP9D_MPP_REFINFO_DATA                      ((0x2443  << 2) + 0xfe320000)
//////////////////////////////////////////////////////////////////////////////
///// AV1 Decoder Registers                               ////////////////////
//////////////////////////////////////////////////////////////////////////////
//`define     AV1D_IPP_DIR_CFG                  8'h90
// [0]      -- edge_filter_enable
// [31:1]   -- reserved
// refid to global motion warped-mode matrix lookup table
#define AV1D_MPP_REF2WMMAT_TBL_CONF_ADDR           ((0x2491  << 2) + 0xfe320000)
// [0]      -- gm_wmmat lookup table switch 0:sw 1:hw : read and write
// [1]      -- access type 1:wr 0:rd  : sw access type
// [2]      -- auto index increment
// [7:3]    -- reserved
// [10:8]   -- start refid :: 0 through 7
// [13:11]  -- start matrix entry index :: 0 through 7
// [29:14]  -- reserved
// [30]     -- wr-bank : 2-banks: possible ping-pong
// [31]     -- rd-bank
#define AV1D_MPP_REF2WMMAT_TBL_DATA                ((0x2492  << 2) + 0xfe320000)
// [26:0]   -- global motion warped-mode matrix  r/w  32byte aligned
// [31:27]  -- reserved
#define AV1D_MPP_ORDERHINT_CFG                     ((0x2493  << 2) + 0xfe320000)
// [3:0]    current frame orderhintbits                                           // [31:0]   curr frame POC (range -2^31 ~ 2^31-1)
// [7:4]    reserved                                                              // SHARED BY VVC
// [15:8]   current frame orderhint
// [31:8]   reserved
#define AV1D_MPP_MISC_CFG                          ((0x2494  << 2) + 0xfe320000)
// [0]      -- frame_force_integer_mv
// [31:1]   -- reserved
//////////////////////////////////////////////////////////////////////////////
///// Multi-core COnfiguration Registers                  ////////////////////
//////////////////////////////////////////////////////////////////////////////
#define HEVCD_IPP_MULTICORE_CFG                    ((0x24a0  << 2) + 0xfe320000)
// [0]      -- multi-core-enable
// [3:1]    -- reserved
// [4]      -- intra-lbuf write_mode 0:ddr 1:fifo
// [5]      -- intra_lbuf read_mode 0:ddr 1:fifo
// [31:6]   -- reserved
#define HEVCD_IPP_MULTICORE_LINE_CTL               ((0x24a1  << 2) + 0xfe320000)
// [11:0]   -- mcore_first_lcu_row, first row processed by this core, programmed at tile/frame sof
// [15:12]  -- reserved
// [27:16]  -- mcore_last_lcu_row, last row processed by this core, programmed at tile/frame sof
// [31:28]  -- reserved
#define HEVCD_IPP_LINEBUFF_BASE2                   ((0x24a2  << 2) + 0xfe320000)
// [31:14]  -- intra-prediction line-buffer 16KByte axi address
//              [single-core:nu multi-core:rd]
// [13:0]   -- reserved
#define HEVCD_IPP_DYN_CACHE                        ((0x24a3  << 2) + 0xfe320000)
// [0]	    dyn_cache_en
// [1]	    n_hcache
// [5:2]    mode change num
#define HEVCD_IPP_CTRL0                            ((0x24a4  << 2) + 0xfe320000)
#define HEVCD_IPP_CTRL1                            ((0x24a5  << 2) + 0xfe320000)
#define HEVCD_IPP_CTRL2                            ((0x24a6  << 2) + 0xfe320000)
#define HEVCD_IPP_CTRL3                            ((0x24a7  << 2) + 0xfe320000)
#define HEVCD_MCR_FIXSIZE_CFG                      ((0x24a8  << 2) + 0xfe320000)
// [15]     -- fix size sel
// [14:0]   -- fix buffer size
//////////////////////////////////////////////////////////////////////////////
///// CRC Registers                                       ////////////////////
//////////////////////////////////////////////////////////////////////////////
#define HEVCD_MPP_CRC_CNTL                         ((0x24a9  << 2) + 0xfe320000)
// [3:0]    -- crc_seed_load_idx
// [7:4]    -- crc_val_rd_idx
#define HEVCD_MPP_CRC_SEED                         ((0x24aa  << 2) + 0xfe320000)
// [31:0]   -- cntl_crc_seed
#define HEVCD_MPP_CRC_VAL                          ((0x24ab  << 2) + 0xfe320000)
#define HEVCD_MCR_CRC_CTRL                         ((0x24ac  << 2) + 0xfe320000)
// [3:0]    -- crc_seed_load_idx
// [7:4]    -- crc_val_rd_idx
#define HEVCD_MCR_CRC_SEED                         ((0x24ad  << 2) + 0xfe320000)
// [31:0]   -- cntl_crc_seed
#define HEVCD_MCR_CRC_VAL                          ((0x24ae  << 2) + 0xfe320000)
//////////////////////////////////////////////////////////////////////////////
///// VVC Decoder Registers                               ////////////////////
//////////////////////////////////////////////////////////////////////////////
#define VVC_MPP_REF0_POC_CFG                       ((0x24b0  << 2) + 0xfe320000)
// [31:0]   -- reference_POC
#define VVC_MPP_REF1_POC_CFG                       ((0x24b1  << 2) + 0xfe320000)
// [31:0]   -- reference_POC
#define VVC_MPP_REF_IS_LONGTERM                    ((0x24b2  << 2) + 0xfe320000)
// [15:0]   -- ref0~ref15(list0) is longterm
// [31:16]  -- ref0~ref15(list1) is longterm
#define VVC_MPP_CHROMA_COLLOCATED_CFG              ((0x24b3  << 2) + 0xfe320000)
// [0]      -- chroma_hcollocated_flag
// [1]      -- chroma_vcollocated_flag
// [31:2]   -- reserved
#define VVC_MPP_REF_WRAPAROUND_CFG                 ((0x24b4  << 2) + 0xfe320000)
// [15]     -- warparound_enable
// [14:0]   -- wraparound_offset
#define VVC_MPP_SUBPIC_START                       ((0x24b5  << 2) + 0xfe320000)
// [11:0]   -- subpic_start_X_in_ctu
// [23:12]  -- subpic_start_Y_in_ctu
// [24]     -- num of subpictures > 1 (sps_num_subpics_minus1 > 0)
// [25]     -- subpic_treated_as_pic
#define VVC_MPP_SUBPIC_SIZE                        ((0x24b6  << 2) + 0xfe320000)
// [11:0]   -- subpic_width_in_ctu_m1
// [23:12]  -- subpic_height_in_ctu_m1
#define VVC_MPP_SCALING_WIN_OFFSET                 ((0x24b7  << 2) + 0xfe320000)
// [18:0]   -- scaling_win_left/top_offset
// [19]     -- 0: left 1: top
// [31:20]  -- reserved
#define VVC_MPP_CURR_PROF_ENABLE                   ((0x24b8  << 2) + 0xfe320000)
// [0]      -- enable PROF(sps && picheader)
// [31:1]   -- reserved
#define VVC_MPP_CANVAS_ID_L0                       ((0x24b9  << 2) + 0xfe320000)
// [31:30]  -- address 0-2
// [29:0]   -- six canvasid
#define VVC_MPP_CANVAS_ID_L1                       ((0x24ba  << 2) + 0xfe320000)
// [31:30]  -- address 0-2
// [29:0]   -- six canvasid
#define VVC_MPP_MV_WRPTR                           ((0x24bb  << 2) + 0xfe320000)
// [31:0]   -- comv_wrptr
#define VVC_MPP_SLICE_INFO                         ((0x24bc  << 2) + 0xfe320000)
// [1:0]    -- slice_type
// [5:2]    -- lcu_size_log2
// [6]      -- is_monochroma
#define VVC_MPP_AXI_CTL                            ((0x24bd  << 2) + 0xfe320000)
// [0:7]    -- reserved
// [11:8]   -- AXI_WR_ID
// [14:12]  -- AXI_AWSIZE
// [16:15]  -- AXI_AWBURST
// [18:17]  -- AXI_AWLOCK
// [22:19]  -- AXI_AWCACHE
// [25:23]  -- AXI_AWPROT
// [31:26]  -- reserved
#define VVC_MPP_LCU_INFO                           ((0x24be  << 2) + 0xfe320000)
// [15:0]   -- lcu_x_num
// [31:16]  -- lcu_y_num
#define VVC_MPP_RPR_REFINFO                        ((0x24bf  << 2) + 0xfe320000)
// [31]     -- 0: refL0 1: refL1
// [30:27]  -- refIdx
// [26:24]  -- field config:  000: refWidth[14:0]
//                            001: refHeifht[14:0]
//                            010: scaleX[15:0]
//                            011: scaleY[15:0]
//                            100: ref_left_win_scaling_offset[18:0]
//                            101: ref_top_win_scaling_offset[18:0]
//
//////////////////////////////////////////////////////////////////////////////
///// LCEVC Decoder Registers                             ////////////////////
//////////////////////////////////////////////////////////////////////////////
// Shared registers
// set LCEVC fmt  : `HEVCD_IPP_TOP_CNTL : [5:3] <= 3'b101;
// set base_depth : `HEVCD_IPP_BITDEPTH_CONFIG : [1:0] <= 2'b00(8bit), 2'b10(10bit)
// set enh_depth  : `HEVCD_IPP_BITDEPTH_CONFIG : [3:2] <= 2'b00(8bit), 2'b10(10bit)
#define LCEVC_MPP_CONFIG                           ((0x24d0  << 2) + 0xfe320000)
// [8]      -- predicted_residual_enabled
// [7]      -- level1_depth_flag
// [6:4]    -- upsample filter type( 0:Nearest, 1:Linear, 2:Cubic, 3:ModifiedCubic, 4:AdaptiveCubic )
// [3:0]    -- {l1_scaling_mode(0: None 1:1D 2:2D), l2_scaling_mode}
#define LCEVC_MPP_FILT_EXT_COEFF_L                 ((0x24d1  << 2) + 0xfe320000)
// [31:0]   -- {upsampling_coefficients[1], upsampling_coefficients[0]}
#define LCEVC_MPP_FILT_EXT_COEFF_H                 ((0x24d2  << 2) + 0xfe320000)
// [31:0]   -- {upsampling_coefficients[3], upsampling_coefficients[2]}
//
// Closing file:  hevc_ipp_regs.h
//
//------------------------------------------------------------------------------
// HEVC_DBLK and dual core DBLK1 module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_dblk_regs.h
//
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_DBLK_CBUS_BASE = 0x05
// -----------------------------------------------
//`define DOS_HEVC_DBLK_CBUS_BASE_DBE1        8'h0a
//cfg0[0];        //software_reset
//cfg0[1];        //status clear, only for axi error or pic_done
//cfg0[2];        //clock_forced_on_all
//cfg0[3];        //clock_forced_off_all
//cfg0[11:8];     //PU FIFO Threshold   , 0:16 1:1 ... 1:15
//cfg0[15:12];    //TU FIFO Threshold>>4, 0:16<<4 1:1<<4 ... 1:15<<4
//cfg0[29:16];    //clock_forced_on_submodules
#define HEVC_DBLK_CFG0                             ((0x2500  << 2) + 0xfe320000)
//cfg1[1:0];      //ctb_size 0:64x64 1:32x32 2:16x16
//cfg1[2];        //ignore_out_of_boundary
//cfg1[3];        //pcm_loop_filter_disabled_flag
//cfg1[8:4];      //pps_cb_qp_offset (-12~12,inclusive)
//cfg1[13:9];     //pps_cr_qp_offset (-12~12,inclusive)
//cfg1[14];       //ctbx,y swap in pu i/f
//cfg1[15];       //sao_corner_45_degree_all_software_control
#define HEVC_DBLK_CFG1                             ((0x2501  << 2) + 0xfe320000)
//cfg2[15:0];     //picture_size_width
//cfg2[31:16];    //picture_size_height
#define HEVC_DBLK_CFG2                             ((0x2502  << 2) + 0xfe320000)
//cfg3[3:0];      //parameter_axi_arid
//cfg3[7:4];      //parameter_axi_awid
//cfg3[11:8];     //parameter_axi_wid
//cfg3[12];       //parameter_axi_not_check_write_response
//cfg3[19:16];    //data_axi_arid
//cfg3[23:20];    //data_axi_awid
//cfg3[27:24];    //data_axi_wid
//cfg3[28];       //data_axi_not_check_write_response
#define HEVC_DBLK_CFG3                             ((0x2503  << 2) + 0xfe320000)
//cfg4[31:0];     //parameter_axi_start_address
#define HEVC_DBLK_CFG4                             ((0x2504  << 2) + 0xfe320000)
//cfg5[31:0];     //data_axi_start_address
#define HEVC_DBLK_CFG5                             ((0x2505  << 2) + 0xfe320000)
//cfg6[9:0];      //tile_ctbx
//cfg6[25:16];    //tile_ctby
//cfg6[31];       //tile_enabled
#define HEVC_DBLK_CFG6                             ((0x2506  << 2) + 0xfe320000)
//cfg7[9:0];      //tile_ctbxsize
//cfg7[25:16];    //tile_ctbysize
#define HEVC_DBLK_CFG7                             ((0x2507  << 2) + 0xfe320000)
//cfg8[9:0];      //start_ctbx, normally equals to tile_ctbx
//cfg8[25:16];    //start_ctby, normally equals to tile_ctby
//cfg8[31];       //start, self_cleared signal, normally set it at the begin of tile
#define HEVC_DBLK_CFG8                             ((0x2508  << 2) + 0xfe320000)
//cfg9[0]         //loop_filter_across_tiles_enabled_flag
//cfg9[1]         //loop_filter_across_slices_enabled_flag
//cfg9[2]         //deblocking_filter_disabled_flag
//cfg9[6:3]       //beta_offset_div2 (-6~6,inclusive)
//cfg9[10:7]      //tc_offset_div2 (-6~6,inclusive)
#define HEVC_DBLK_CFG9                             ((0x2509  << 2) + 0xfe320000)
//cfga[4:0]       //corner45degree{FIFO_CNT}
//cfga[31:27]     //corner45degree{EN,FIFO_CLR,FIFO_PUSH,DATA,DATA_SEL}
#define HEVC_DBLK_CFGA                             ((0x250a  << 2) + 0xfe320000)
//cfgb[3:0]       //0:HEVC 1:VP9 ...
#define HEVC_DBLK_CFGB                             ((0x250b  << 2) + 0xfe320000)
//cfgc[31:0]      //cfg_addr_y1
#define HEVC_DBLK_CFGC                             ((0x250c  << 2) + 0xfe320000)
//cfgd[31:0]      //cfg_alfpar
#define HEVC_DBLK_CFGD                             ((0x250d  << 2) + 0xfe320000)
//cfge[31:0]
#define HEVC_DBLK_CFGE                             ((0x250e  << 2) + 0xfe320000)
#define HEVC_DBLK_STS0                             ((0x250f  << 2) + 0xfe320000)
#define HEVC_DBLK_STS1                             ((0x2510  << 2) + 0xfe320000)
//cfg11[31:0]
#define HEVC_DBLK_CFG11                            ((0x2511  << 2) + 0xfe320000)
//cfg12[31:0]
#define HEVC_DBLK_CFG12                            ((0x2512  << 2) + 0xfe320000)
//cfg13[31:0]
#define HEVC_DBLK_CFG13                            ((0x2513  << 2) + 0xfe320000)
//cfg14[31:0]
#define HEVC_DBLK_CFG14                            ((0x2514  << 2) + 0xfe320000)
// cfgs for av1 cdef
#define HEVC_DBLK_CDEF0                            ((0x2515  << 2) + 0xfe320000)
#define HEVC_DBLK_CDEF1                            ((0x2516  << 2) + 0xfe320000)
#define HEVC_DBLK_CDEF2                            ((0x2517  << 2) + 0xfe320000)
#define HEVC_DBLK_CDEF3                            ((0x2518  << 2) + 0xfe320000)
#define HEVC_DBLK_CDEF4                            ((0x2519  << 2) + 0xfe320000)
#define HEVC_DBLK_CDEF5                            ((0x251a  << 2) + 0xfe320000)
// cfgs for av1 upscaling
// ups0[15:0] upscl_picsizex
// ups0[16] use_superre::upscaling enable
// ups0[19:17] denominator
// ups1[15:0] upscaled x0 luma
// ups1[31:16] upscaled x0 chroma
// ups2[29:0] x0_qn luma
// ups3[29:0] x0_qn chroma
// ups4[29:0] x_step luma
// ups5[29:0] x_step luma
#define HEVC_DBLK_UPS0                             ((0x251b  << 2) + 0xfe320000)
#define HEVC_DBLK_UPS1                             ((0x251c  << 2) + 0xfe320000)
#define HEVC_DBLK_UPS2                             ((0x251d  << 2) + 0xfe320000)
#define HEVC_DBLK_UPS3                             ((0x251e  << 2) + 0xfe320000)
#define HEVC_DBLK_UPS4                             ((0x251f  << 2) + 0xfe320000)
#define HEVC_DBLK_UPS5                             ((0x2520  << 2) + 0xfe320000)
//cfgs for av1 lrf
//lrf0[0] lrf_enable
//lrf0[4:1] lrf_unitsize
//lrf1[31:0] lrf_unitnum
#define HEVC_DBLK_LRF0                             ((0x2521  << 2) + 0xfe320000)
#define HEVC_DBLK_LRF1                             ((0x2522  << 2) + 0xfe320000)
//cfgs for av1 dblk
//dblk0[23:0] base_lvl
//dblk1[6:0] for mode_ref_lvl
//dblk2[31:0] for seg_lvl
#define HEVC_DBLK_DBLK0                            ((0x2523  << 2) + 0xfe320000)
#define HEVC_DBLK_DBLK1                            ((0x2524  << 2) + 0xfe320000)
#define HEVC_DBLK_DBLK2                            ((0x2525  << 2) + 0xfe320000)
// cfgs for AXI ADDRESS PREFIX
#define HEVC_DBLK_PREFIX                           ((0x2526  << 2) + 0xfe320000)
// [1:0]   -- dblk cpi
// [3:2]   -- dblk xio
// [5:4]   -- evan
// [7:6]   -- cedf
// [9:8]   -- upscl
// [11:10] -- alf aps
#define HEVC_DBLK_BUSYSEL                          ((0x2527  << 2) + 0xfe320000)
#define HEVC_DBLK_SHADOWMODE_CNTL                  ((0x2528  << 2) + 0xfe320000)
// [0]      -- shadow_mode_enbl
// [3:1]    -- reserved
// [4]      -- shadow_armed
// [31:5]   -- reserved
//
// registers need shadowed
//   HEVC_DBLK_CFG6
//   HEVC_DBLK_CFG7
//   HEVC_DBLK_CFG8
#define HEVC_DBLK_MCP                              ((0x2529  << 2) + 0xfe320000)
#define HEVC_DBLK_SLICNT                           ((0x252a  << 2) + 0xfe320000)
#define HEVC_DBLK_INTRPT                           ((0x252b  << 2) + 0xfe320000)
#define HEVC_DBLK_LMCS_DELTA_CW_INDEX              ((0x252c  << 2) + 0xfe320000)
// [4:0]    -- cfg_lmcs_delta_cw_index
#define HEVC_DBLK_LMCS_DELTA_CW_DATA               ((0x252d  << 2) + 0xfe320000)
// [15:0]   -- cfg_lmcs_delta_cw[cfg_lmcs_delta_cw_index]
#define HEVC_DBLK_LMCS_DELTA_CTRL                  ((0x252e  << 2) + 0xfe320000)
// [03:00]  -- resv
// [07:04]  -- cfg_lmcs_min_idx(0)
// [11:08]  -- cfg_lmcs_max_idx(0)
// [15:12]  -- resv
// [16]  -- lmi_bypass(0)
// [17]  -- lmi_on(0)
// [30:18]  -- resv
// [31]  -- lmi_cfg_start WO (write only,write "1" to generate one pulse start signal)
#define HEVC_DBLK_SAO0                             ((0x2540  << 2) + 0xfe320000)
#define HEVC_DBLK_SAO1                             ((0x2541  << 2) + 0xfe320000)
#define HEVC_DBLK_SAO2                             ((0x2542  << 2) + 0xfe320000)
#define HEVC_DBLK_SAO3                             ((0x2543  << 2) + 0xfe320000)
#define HEVC_DBLK_ALF0                             ((0x2544  << 2) + 0xfe320000)
#define HEVC_DBLK_ALF1                             ((0x2545  << 2) + 0xfe320000)
#define HEVC_DBLK_ALF2                             ((0x2546  << 2) + 0xfe320000)
#define HEVC_DBLK_ALF3                             ((0x2547  << 2) + 0xfe320000)
// VirtualBoundaryVertical [31:16]ver0 [15:0]ver_number
#define HEVC_DBLK_VBVER                            ((0x2548  << 2) + 0xfe320000)
// VirtualBoundaryVertical [31:16]ver2 [15:0]ver1
#define HEVC_DBLK_VBVER1                           ((0x2549  << 2) + 0xfe320000)
// VirtualboundaryHorizontal [31:16]hor0 [15:0]hor_number
#define HEVC_DBLK_VBHOR                            ((0x254a  << 2) + 0xfe320000)
// VirtualboundaryHorizontal [31:16]hor2 [15:0]hor1
#define HEVC_DBLK_VBHOR1                           ((0x254b  << 2) + 0xfe320000)
// SUBPIC [15:0]:subPic index, [16]:lpf_across_subpic_enabled,
#define HEVC_DBLK_SUBPIC                           ((0x254c  << 2) + 0xfe320000)
// EOT [31]:eot_flag [25:16]:eot_ctuy [9:0]:eot_ctux (for OW only)
#define HEVC_DBLK_EOT                              ((0x254d  << 2) + 0xfe320000)
#define HEVC_LPF_ERR_HANDLE                        ((0x254e  << 2) + 0xfe320000)
// [09:00] -- start ctux
// [25:16] -- start ctuy
// [30]    -- vdec mode
// [31]    -- ctu_start
#define HEVC_LPF_CRC_CTRL                          ((0x2550  << 2) + 0xfe320000)
// [0] -- lpf crc enable
// [4:1] -- lpf crc index
#define HEVC_LPF_CRC_VAL                           ((0x2551  << 2) + 0xfe320000)
// [31:0] -- lpf crc value
#define HEVC_LPF_DYNCLKGATE_CONFIG                 ((0x2552  << 2) + 0xfe320000)
#define HEVC_LPF_DCM_FRM_REQ                       ((0x2553  << 2) + 0xfe320000)
//[9]-- dcm_frm_req_mode
//[8]-- dcm_frm_req_start
//[7:0] -- dcm_frm_mcr_canvas
//
// Closing file:  hevc_dblk_regs.h
//
//------------------------------------------------------------------------------
// HEVC_SAO and dual core SAO1 module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_sao_regs.h
//
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_SAO_CBUS_BASE = 0x06
// -----------------------------------------------
//`define DOS_HEVC_SAO_CBUS_BASE_DBE1    8'h0b
#define HEVC_SAO_VERSION                           ((0x2600  << 2) + 0xfe320000)
//  [31:0]  reversion               default:32'h00020001
#define HEVC_SAO_CTRL0                             ((0x2601  << 2) + 0xfe320000)
//  [3:0]   lcu_size_log2
//  [27:4]  reserved
//  [28]    vp9_mode:0=not vp9 mode,1=vp9 mode(default:0)
//  [31:29] reserved
#define HEVC_SAO_CTRL1                             ((0x2602  << 2) + 0xfe320000)
//  [31:24] ar_fifo1_axi_thred
//  [23:16] ar_fifo0_axi_thred
//  [15:14] axi_linealign, 0-16bytes, 1-32bytes, 2-64bytes (default=1)
//  [13:12] axi_aformat, 0-Linear, 1-32x32, 2-64x32
//  [11:08] axi_lendian_C
//  [07:04] axi_lendian_Y
//  [3]     reserved
//  [2]     clk_forceon
//  [1]     dw_disable:disable double write output
//  [0]     cm_disable:disable compress output
#define HEVC_SAO_INT_EN                            ((0x2603  << 2) + 0xfe320000)
//  [0]     sao_int_enable
//  [1]     sao_int_amrisc_level
//  [2]     sao_int_cpu_level
//  [3]     slice_done_int_amrisc_enable
//  [4]     slice_done_int_cpu_enable
//  [15]    disable_sao_int_clock_gating
//  [22]    OW Picture Done: 1=OW picture is done, 0=picture is not done, default:0
//  [26]    shadow_armed
//  [27]    shadow_mode_enbl
//  [28]    OW_TO_LPF_READY:0=not ready,1=ready
//  [29]    LPF_TO_OW_VALID:0=not valid,1=valid
//  [30]    LPF_IS_DONE:0=LPF is ON/BUSY,1=LPF/DBLK is DONE/OFF
//  [31]    OW_IS_ON:1=OW is ON/BUSY,0=OW is DONW/OFF
//  Other bits are reserved and RO
#define HEVC_SAO_INT_STATUS                        ((0x2604  << 2) + 0xfe320000)
//  [0]     slice_done IRQ
//  [31]    write "1"=slice start(self clear,read always return "0")
#define HEVC_SAO_PIC_SIZE                          ((0x2605  << 2) + 0xfe320000)
//  [15:0]  pic_width[15:0]
//  [31:16] pic_height[15:0]
#define HEVC_SAO_PIC_SIZE_LCU                      ((0x2606  << 2) + 0xfe320000)
//  [15:0]  lcu_x_num_1[15:0]   (=lcu_x_total-1)
//  [31:16] lcu_y_num_1[15:0]   (=lcu_y_total-1)
#define HEVC_SAO_TILE_START                        ((0x2607  << 2) + 0xfe320000)
//  [15:0]  tile_start_lcu_x[15:0]
//  [31:16] tile_start_lcu_y[15:0]
#define HEVC_SAO_TILE_SIZE_LCU                     ((0x2608  << 2) + 0xfe320000)
//  [15:0]  tile_width_lcu[15:0]
//  [31:16] tile_height_lcu[15:0]
#define HEVC_SAO_AXI_WCTRL                         ((0x2609  << 2) + 0xfe320000)
#define HEVC_SAO_AXI_RCTRL                         ((0x260a  << 2) + 0xfe320000)
#define HEVC_SAO_Y_START_ADDR                      ((0x260b  << 2) + 0xfe320000)
#define HEVC_SAO_Y_LENGTH                          ((0x260c  << 2) + 0xfe320000)
#define HEVC_SAO_C_START_ADDR                      ((0x260d  << 2) + 0xfe320000)
#define HEVC_SAO_C_LENGTH                          ((0x260e  << 2) + 0xfe320000)
#define HEVC_SAO_Y_WPTR                            ((0x260f  << 2) + 0xfe320000)
#define HEVC_SAO_C_WPTR                            ((0x2610  << 2) + 0xfe320000)
#define HEVC_SAO_ABV_START_ADDR                    ((0x2611  << 2) + 0xfe320000)
#define HEVC_SAO_VB_WR_START_ADDR                  ((0x2612  << 2) + 0xfe320000)
#define HEVC_SAO_VB_RD_START_ADDR                  ((0x2613  << 2) + 0xfe320000)
#define HEVC_SAO_ABV_WPTR                          ((0x2614  << 2) + 0xfe320000)
#define HEVC_SAO_ABV_RPTR                          ((0x2615  << 2) + 0xfe320000)
#define HEVC_SAO_VB_WPTR                           ((0x2616  << 2) + 0xfe320000)
#define HEVC_SAO_VB_RPTR                           ((0x2617  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_MODE0                         ((0x261e  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_MODE1                         ((0x261f  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL2                             ((0x2620  << 2) + 0xfe320000)
//[[23:16]=aw_fifo2_axi_thred[7:0],default:0x20
#define HEVC_SAO_CTRL3                             ((0x2621  << 2) + 0xfe320000)
//[0]  VVC MODE 0=not VVC mode,1=VVC mode (default:0)
//[1]  Double write P010 MODE 0=not P010 mode 1=P010 mode (default:0)
//[2]  Triple write mode,0=off,1=triple write on,(default:0)
//[3]  Triple write P010 MODE 0=not P010 mode 1=P010 mode (default:0)
//[31:4] reserved
#define HEVC_SAO_CTRL4                             ((0x2622  << 2) + 0xfe320000)
//pic_height_ext_r,pic_width_ext_r
#define HEVC_SAO_CTRL5                             ((0x2623  << 2) + 0xfe320000)
//[23:22]  dw_v1_ctrl   default:2'b11
//[21:20]  dw_v0_ctrl   default:2'b11
//[19:18]  dw_h1_ctrl   default:2'b11
//[17:16]  dw_h0_ctrl   default:2'b11
//[14]    av1_mode:0=not av1 mode,1=av1 mode(default:0)
//[13]    avs2/avs3_mode:0=not avs2/avs3 mode,1=avs2/avs3 mode(default:0)
//[7]  blk_unc_force   0=NOT force-uncompress 1=force-uncompress default:0
//[01:00]  SYS USE FOR TEMP REGISTERS(FGS)
#define HEVC_SAO_CTRL6                             ((0x2624  << 2) + 0xfe320000)
//pad_v_cbus[9:0]
//pad_u_cbus[9:0]
//pad_y_cbus[9:0]
#define HEVC_SAO_CTRL7                             ((0x2625  << 2) + 0xfe320000)
//ar_fifo5_axi_thred
//aw_fifo5_axi_thred
//aw_fifo4_axi_thred
//aw_fifo3_axi_thred
#define HEVC_CM_BODY_START_ADDR                    ((0x2626  << 2) + 0xfe320000)
#define HEVC_CM_BODY_LENGTH                        ((0x2627  << 2) + 0xfe320000)
#define HEVC_CM_HEADER_START_ADDR                  ((0x2628  << 2) + 0xfe320000)
#define HEVC_CM_HEADER_LENGTH                      ((0x2629  << 2) + 0xfe320000)
#define HEVC_CM_COLOR                              ((0x262a  << 2) + 0xfe320000)
//cm_color_v_cfg_cbus
//cm_color_u_cfg_cbus
//cm_color_y_cfg_cbus
#define HEVC_CM_HEADER_OFFSET                      ((0x262b  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL8                             ((0x262c  << 2) + 0xfe320000)
//axi_idle_thred=sao_ctrl8[15:0]
#define HEVC_SAO_CTRL9                             ((0x262d  << 2) + 0xfe320000)
//[10] dw_output_sel:0=nv21,1=compress,default=0
//[11] fgs_bypass:0=bypass,1=not bypass,default=0
//[16] fgs_table_disable:0=enable 1=disable,default=0
//[17] fgs_dma_disable:0=enable 1=disable,default=0
//[18] fgs_core_disable:0=enable 1=disable,default=0
//[23:20] fgs_dma_axi_lendian
#define HEVC_SAO_CTRL10                            ((0x262e  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL11                            ((0x262f  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_0                        ((0x2630  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_1                        ((0x2631  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_2                        ((0x2632  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_3                        ((0x2633  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_4                        ((0x2634  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_5                        ((0x2635  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_6                        ((0x2636  << 2) + 0xfe320000)
#define HEVC_SAO_DBG_DATA_7                        ((0x2637  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_WR                            ((0x2638  << 2) + 0xfe320000)
//RO:mmu_cm_body_ddr_addr
#define HEVC_SAO_MMU_STATUS                        ((0x2639  << 2) + 0xfe320000)
//Read Only
//[31:16]   mmu_cmd_rd_cnt[15:0]
//[15:0]    reserved0[15:0]
#define HEVC_SAO_MMU_VH0_ADDR                      ((0x263a  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_VH1_ADDR                      ((0x263b  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_WPTR                          ((0x263c  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_RPTR                          ((0x263d  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_DMA_CTRL                      ((0x263e  << 2) + 0xfe320000)
//[31:6] mmu_dma_base_address
//[5:1]  reserved 0
//[0]    mmu_dma_enable
#define HEVC_SAO_MMU_DMA_STATUS                    ((0x263f  << 2) + 0xfe320000)
//[31:1] reserved0
//[0]    dma_idle
#define HEVC_CM_CORE_STATUS                        ((0x2640  << 2) + 0xfe320000)
//[0]    tile_busy
//[30:1] reserved 0
//[31]   mmu_4kbuffer_empty
#define HEVC_SAO_MMU_RESET_CTRL                    ((0x2641  << 2) + 0xfe320000)
//[31:1] reserved 0
//[0]    sw_rst_mmu
#define HEVC_CM_LOSSY_QUANT_CTRL                   ((0x2642  << 2) + 0xfe320000)
//[0]    lossy_quant_enable
//[3:1]  reserved 0
//[7:4]  luma_bcleav_offset
//[11:8] chroma_bcleav_offset
//[31:12] reserved 0
#define HEVC_CM_LOSSY_RQUANT_YCLUT_ACCCONFIG       ((0x2643  << 2) + 0xfe320000)
// ID to bctree quant lookup table 2x12
// [31:12]  reserved
// [11:8]   access_index
// [7:2]    reserved
// [1]      auto_inc_read
// [0]      auto_inc_write
#define HEVC_CM_LOSSY_RQUANT_YCLUT_DATA            ((0x2644  << 2) + 0xfe320000)
// Id[3:0]  --> {chroma_rquant[3:0],luma_rquant[3:0]}
#define HEVC_CM_LOSSY_IQUANT_YCLUT_ACCCONFIG       ((0x2645  << 2) + 0xfe320000)
// ID to mintree quant lookup table 2x12
// [31:12]  reserved
// [11:8]   access_index
// [7:2]    reserved
// [1]      auto_inc_read
// [0]      auto_inc_write
#define HEVC_CM_LOSSY_IQUANT_YCLUT_DATA            ((0x2646  << 2) + 0xfe320000)
// Id[3:0]  --> {chroma_iquant[3:0],luma_iquant[3:0]}
#define HEVC_CM_AV1_TILE_LOC_X                     ((0x2647  << 2) + 0xfe320000)
// AV1 Tile info -- due to width superscaling in lpf
// [15:0]   tile_start_x
// [31:16]  tile_end_x
#define HEVC_CM_AV1_TILE_LOC_Y                     ((0x2648  << 2) + 0xfe320000)
// AV1 Tile info -- due to width superscaling in lpf
// [15:0]   tile_start_y
// [31:16]  tile_end_y
#define HEVC_CM_CORE_CTRL                          ((0x2649  << 2) + 0xfe320000)
// [0]      cfg_av1_loopfilter_bypass (0)
// [3:1]    reserved
// [07:04]  axi_lendian_Y (0)
// [11:08]  axi_lendian_C (0)
// [31:12]   reserved
#define HEVC_CM_HEADER_START_ADDR2                 ((0x264a  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_WR2                           ((0x264b  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_DMA_CTRL2                     ((0x264c  << 2) + 0xfe320000)
//[31:6] mmu_dma_base_address2
//[5:1]  reserved 0
//[0]    mmu_dma_enable2
#define HEVC_SAO_MMU_VH0_ADDR2                     ((0x264d  << 2) + 0xfe320000)
#define HEVC_SAO_MMU_VH1_ADDR2                     ((0x264e  << 2) + 0xfe320000)
#define HEVC_CM_CORE_STATUS2                       ((0x264f  << 2) + 0xfe320000)
//[0]    tile_busy
//[30:1] reserved 0
//[31]   mmu_4kbuffer_empty
//
#define HEVC_SAO_MMU_STATUS2                       ((0x2650  << 2) + 0xfe320000)
//Read Only
//[31:16]   mmu_cmd_rd_cnt2[15:0]
//[15:0]    reserved0[15:0]
//
#define HEVC_CM_LOSSY_QUANT_CTRL2                  ((0x2652  << 2) + 0xfe320000)
//[0]    lossy_quant_enable
//[3:1]  reserved 0
//[7:4]  luma_bcleav_offset
//[11:8] chroma_bcleav_offset
//[31:12] reserved 0
#define HEVC_CM_LOSSY_RQUANT_YCLUT_ACCCONFIG2      ((0x2653  << 2) + 0xfe320000)
// ID to bctree quant lookup table 2x12
// [31:12]  reserved
// [11:8]   access_index
// [7:2]    reserved
// [1]      auto_inc_read
// [0]      auto_inc_write
#define HEVC_CM_LOSSY_RQUANT_YCLUT_DATA2           ((0x2654  << 2) + 0xfe320000)
// Id[3:0]  --> {chroma_rquant[3:0],luma_rquant[3:0]}
#define HEVC_CM_LOSSY_IQUANT_YCLUT_ACCCONFIG2      ((0x2655  << 2) + 0xfe320000)
// ID to mintree quant lookup table 2x12
// [31:12]  reserved
// [11:8]   access_index
// [7:2]    reserved
// [1]      auto_inc_read
// [0]      auto_inc_write
#define HEVC_CM_LOSSY_IQUANT_YCLUT_DATA2           ((0x2656  << 2) + 0xfe320000)
// Id[3:0]  --> {chroma_iquant[3:0],luma_iquant[3:0]}
#define HEVC_CM_AV1_TILE_LOC_X2                    ((0x2657  << 2) + 0xfe320000)
// AV1 Tile info -- due to width superscaling in lpf
// [15:0]   tile_start_x
// [31:16]  tile_end_x
#define HEVC_CM_AV1_TILE_LOC_Y2                    ((0x2658  << 2) + 0xfe320000)
// AV1 Tile info -- due to width superscaling in lpf
// [15:0]   tile_start_y
// [31:16]  tile_end_y
#define HEVC_CM_CORE_CTRL2                         ((0x2659  << 2) + 0xfe320000)
// [0]      cfg_av1_loopfilter_bypass (0)
// [3:1]    reserved
// [07:04]  axi_lendian_Y (0)
// [11:08]  axi_lendian_C (0)
// [31:12]   reserved
#define HEVC_CM_BODY_START_ADDR2                   ((0x265a  << 2) + 0xfe320000)
#define HEVC_FORCE_YUV_CTRL                        ((0x265b  << 2) + 0xfe320000)
//[0]	CM force Y: 0=off,1=on,default=0
//[1]	CM force U: 0=off,1=on,default=0
//[2]	CM force V: 0=off,1=on,default=0
//[4]	DW force Y: 0=off,1=on,default=0
//[5]	DW force U: 0=off,1=on,default=0
//[6]	DW force V: 0=off,1=on,default=0
#define HEVC_FORCE_YUV_0                           ((0x265c  << 2) + 0xfe320000)
//[9:0]	CM force Y value:default=10'h010
//[19:10]	CM force U value:default=10'h080
//[29:20]	CM force V value:default=10'h080
#define HEVC_FORCE_YUV_1                           ((0x265d  << 2) + 0xfe320000)
//[9:0]	DW force Y value:default=10'h010
//[19:10]	DW force U value:default=10'h080
//[29:20]	DW force V value:default=10'h080
#define HEVC_DW_VH0_ADDDR                          ((0x265e  << 2) + 0xfe320000)
#define HEVC_DW_VH1_ADDDR                          ((0x265f  << 2) + 0xfe320000)
#define HEVC_FGS_IDX                               ((0x2660  << 2) + 0xfe320000)
// [5:0]  :  fgs_idx
// fbs_idx :
// 0 --
//       bit[30]   - bit_depth_10
//       bit[29]   - mc_identity
//       bit[28]   - num_pos_chroma_one_more
//       bit[27:24] - ar_coeff_shift
//       bit[23:20] - scaling_shift
//       bit[19]   - overlap_flag
//       bit[18]   - clip_to_restricted_range
//       bit[17]   - chroma_scaling_from_luma
// 1 --
//       bit[31:30] - grain_scale_shift
//       bit[29:28] - ar_coeff_lag
//       bit[27:20] - ar_coeffs_cr[24]
//       bit[19:12] - ar_coeffs_cb[24]
//       bit[11:8]  - num_cr_points
//       bit[7:4]   - num_cb_points
//       bit[3:0]   - num_y_points
// 2-8   -- scaling_points_y[14][2]
// 9-13  -- scaling_points_cb[10][2]
// 14-18 -- scaling_points_cr[10][2]
// 19-24 -- ar_coeffs_y[0-23]
// 25-30 -- ar_coeffs_cb[0-23]
// 31-36 -- ar_coeffs_cr[0-23]
// 37 --
//       bit[31:24]  - cb_mult
//       bit[23:16]  - cb_luma_mult
//       bit[15:7]   - cb_offset
// 38 --
//       bit[31:24]  - cr_mult
//       bit[23:16]  - cr_luma_mult
//       bit[15:7]   - cr_offset
#define HEVC_FGS_DATA                              ((0x2661  << 2) + 0xfe320000)
#define HEVC_FGS_CTRL                              ((0x2662  << 2) + 0xfe320000)
//       bit[31:16] - random_seed
//       bit[06]   - apply_cr (RO) //assign  apply_cr        =num_cr_points>0 | chroma_scaling_from_luma;
//       bit[05]   - apply_cb (RO) //assign  apply_cb        =num_cb_points>0 | chroma_scaling_from_luma;
//       bit[04]   - apply_lu (RO) //assign  apply_lu        =num_y_points>0;
//       bit[03]   - fgs_not_bypass : 0=fgs bypass 1:=fgs not bypass (default=0)
//       bit[02]   - update_parameters
//       bit[01]   - apply_grain
//       bit[00]   - film gran start
#define HEVC_CM_BODY_LENGTH2                       ((0x2663  << 2) + 0xfe320000)
#define HEVC_CM_HEADER_OFFSET2                     ((0x2664  << 2) + 0xfe320000)
#define HEVC_CM_HEADER_LENGTH2                     ((0x2665  << 2) + 0xfe320000)
#define HEVC_FGS_TABLE_START                       ((0x2666  << 2) + 0xfe320000)
#define HEVC_FGS_TABLE_LENGTH                      ((0x2667  << 2) + 0xfe320000)
#define HEVC_OW_FRAME_CNT                          ((0x2668  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL12                            ((0x2669  << 2) + 0xfe320000)
//	[10]	AV1 DW_NV21 DW_PIC_WIDTH_SEL,0=pic_width,1=pic_width_clip,default=0
//	[11]	AV1 DW_NV21 DW_PIC_HEIGHT_SEL,0=pic_height,1=pic_height_clip,default=0
//	[28]	ow av1 intrabc wresp select, 0=wresp from afbc,1=wresp from DW/NV21 default:0
#define HEVC_SAO_CTRL13                            ((0x266a  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL14                            ((0x266b  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL15                            ((0x266c  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL16                            ((0x266d  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL17                            ((0x266e  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL18                            ((0x266f  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL19                            ((0x2670  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL20                            ((0x2671  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL21                            ((0x2672  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL22                            ((0x2673  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL23                            ((0x2674  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL24                            ((0x2675  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL25                            ((0x2676  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL26                            ((0x2677  << 2) + 0xfe320000)
//[03:02]  dw_v2_ctrl   default:2'b00
//[01:00]  dw_h2_ctrl   default:2'b00
#define HEVC_SAO_CTRL27                            ((0x2678  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL28                            ((0x2679  << 2) + 0xfe320000)
//[31]AFBC_SEC_ENABLE 0=disable 1=enable default:0
//[30:16]AFBC_SEC_Y default:0
//[15:0]AFBC_SEC_X default:0
#define HEVC_SAO_CTRL29                            ((0x267a  << 2) + 0xfe320000)
//[31]DW_SEC_ENABLE 0=disable 1=enable default:0
//[30:16]DW_SEC_Y default:0
//[15:0]DW_SEC_X default:0
#define HEVC_SAO_CTRL30                            ((0x267b  << 2) + 0xfe320000)
#define HEVC_SAO_CTRL31                            ((0x267c  << 2) + 0xfe320000)
//[31:12]  reserved
//[11:10]  triple-write dw_v2_ctrl   default:2'b00
//[09:08]  triple-write dw_v1_ctrl   default:2'b11
//[07:06]  triple-write dw_v0_ctrl   default:2'b11
//[05:04]  triple-write dw_h2_ctrl   default:2'b00
//[03:02]  triple-write dw_h1_ctrl   default:2'b11
//[01:00]  triple-write dw_h0_ctrl   default:2'b11
#define HEVC_SAO_CTRL32                            ((0x267d  << 2) + 0xfe320000)
//  [31:12] Reserved
//  [11:10] triple write axi_linealign, 0-16bytes, 1-32bytes, 2-64bytes (default=1)
//  [09:08] triple write axi_aformat, 0-Linear, 1-32x32, 2-64x32
//  [07:04] triple write axi_lendian_C
//  [03:00] triple write axi_lendian_Y
//`define HEVC_SAO_CTRL33           8'h7e
//`define HEVC_SAO_CTRL34           8'h7f
#define HEVC_OW_AXIADDR_PREFIX                     ((0x267e  << 2) + 0xfe320000)
//[01:00]nv21_addr_prefix
//[03:02]reserved
//[05:04]dw_vh_addr_prefix
//[07:06]reserved
//[09:08]fgs_table_start_addr_prefix
//[11:10]reserved
//[13:12]mmu_dma_baddr_prefix_0(AFBC)
//[15:14]reserved
//[17:16]vinfo_addr_prefix_0(AFBC)
//[19:18]reserved
//[21:20]header_addr_prefix_0(AFBC)
//[23:22]reserved
//[25:24]mmu_dma_baddr_prefix_1(DWCM)
//[27:26]reserved
//[29:28]vinfo_addr_prefix_1(DWCM)
//[31:30]reserved
#define HEVC_OW_AXIADDR_PREFIX2                    ((0x267f  << 2) + 0xfe320000)
//[01:00]header_addr_prefix_1(DWCM)
//[03:02]reserved
#define HEVC_SAO_STATUS0                           ((0x2680  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS1                           ((0x2681  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS2                           ((0x2682  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS3                           ((0x2683  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS4                           ((0x2684  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS5                           ((0x2685  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS6                           ((0x2686  << 2) + 0xfe320000)
#define HEVC_SAO_STATUS7                           ((0x2687  << 2) + 0xfe320000)
//mmu_copy
#define COPY_REG_R0                                ((0x2688  << 2) + 0xfe320000)
#define COPY_REG_R1                                ((0x2689  << 2) + 0xfe320000)
#define COPY_SEL                                   ((0x268a  << 2) + 0xfe320000)
#define COPY_REG_R3                                ((0x268b  << 2) + 0xfe320000)
#define COPY_REG_R4                                ((0x268c  << 2) + 0xfe320000)
#define COPY_REG_R5                                ((0x268d  << 2) + 0xfe320000)
#define HEVC_SAO_SHADOWMODE_CNTL                   ((0x268e  << 2) + 0xfe320000)
// [0]      -- shadow_mode_enbl
// [3:1]    -- reserved
// [4]      -- shadow_armed
// [31:5]   -- reserved
//
// registers need shadowed
//   HEVC_SAO_TILE_START
//   HEVC_SAO_TILE_SIZE_LCU
#define HEVC_SAO_CRC                               ((0x2690  << 2) + 0xfe320000)
//lpf to ow input data CRC
#define HEVC_SAO_CRC_Y                             ((0x2691  << 2) + 0xfe320000)
//lpf to ow input Y data CRC
#define HEVC_SAO_CRC_C                             ((0x2692  << 2) + 0xfe320000)
//lpf to ow input C data CRC
#define HEVC_SAO_CRC_1                             ((0x2693  << 2) + 0xfe320000)
//ow normal decoder loop afbc output CRC
#define HEVC_SAO_CRC_2                             ((0x2694  << 2) + 0xfe320000)
//ow film grain output CRC
#define HEVC_SAO_CRC_3                             ((0x2695  << 2) + 0xfe320000)
//ow double write no-compress(NV21) output CRC
#define HEVC_SAO_CRC_4                             ((0x2696  << 2) + 0xfe320000)
//ow double write compress output CRC
#define HEVC_SAO_CRC_5                             ((0x2697  << 2) + 0xfe320000)
//ow triple write no-compress(NV21) output CRC
#define HEVC_SAO_Y_START_ADDR3                     ((0x2698  << 2) + 0xfe320000)
#define HEVC_SAO_Y_LENGTH3                         ((0x2699  << 2) + 0xfe320000)
#define HEVC_SAO_C_START_ADDR3                     ((0x269a  << 2) + 0xfe320000)
#define HEVC_SAO_C_LENGTH3                         ((0x269b  << 2) + 0xfe320000)
#define HEVC_FORCE_YUV_2                           ((0x269c  << 2) + 0xfe320000)
//[9:0]	DW force Y value:default=10'h010
//[19:10]	DW force U value:default=10'h080
//[29:20]	DW force V value:default=10'h080
#define HEVC_SAO_AXI_CTRL                          ((0x269d  << 2) + 0xfe320000)
#define HEVC_SAO_Y2_START_ADDR                     ((0x26a0  << 2) + 0xfe320000)
#define HEVC_SAO_Y2_LENGTH                         ((0x26a1  << 2) + 0xfe320000)
#define HEVC_SAO_C2_START_ADDR                     ((0x26a2  << 2) + 0xfe320000)
#define HEVC_SAO_C2_LENGTH                         ((0x26a3  << 2) + 0xfe320000)
#define HEVC_SAO_TILE_IDX                          ((0x26a4  << 2) + 0xfe320000)
//[7:0]		TILE_IDX_X (H266/VVC only)
//[15:8]	TILE_IDX_y (H266/VVC only)
//[31:16]	reserved
#define HEVC_SAO_PIC_DONE_RESET                    ((0x26a5  << 2) + 0xfe320000)
//[0]           pic_done reset (for afbc dec)
//
// Closing file:  hevc_sao_regs.h
//
//------------------------------------------------------------------------------
// HEVC_IQIT and dual core IQIT1 module level register offset
//------------------------------------------------------------------------------
//
// Reading file:  hevc_iqit_regs.h
//
// -----------------------------------------------
// CBUS_BASE:  DOS_HEVC_IQIT_CBUS_BASE = 0x07
// -----------------------------------------------
//`define DOS_HEVC_IQIT_CBUS_BASE_DBE1         8'h0c
// [    2] RW en_freeclk.   0=Auto-gated clock for saving power;
//                          1=Free running clock if something wrong with auto-gating.
//                          Default 0.
// [    1] RW enable_clk.   0=Disable clock; 1=Enable clock.        Default 0.
#define HEVC_IQIT_CLK_RST_CTRL                     ((0x2700  << 2) + 0xfe320000)
// [ 5: 4] RW ctb_size.     0=8x8; 1=16x16; 2=32x32; 3=64x64.                       Default 0.
// [    3] RW itr_skip_mode. For dealing with discrepancy between Spec and C model for transform_skip.
//                          0=Follow Spec; 1=Follow C model.                        Default 0.
// [    2] RW scalelist_mode. Applicable only when scalelist_en=1.
//                          0=Use default scaling factor list;
//                          1=Use scaling factor list define in bit stream.
//                          Default 0.
// [    1] RW scalelist_en. 0=Use flat scale; 1=Use scaling factor list.            Default 0.
// [    0] RW diagscan_en.  0=Linear lookup dQ table; 1=Diagonally lookup dQ table. Default 0.
#define HEVC_IQIT_DEQUANT_CTRL                     ((0x2701  << 2) + 0xfe320000)
// [31:10] WR Reserved.                                 Default 0.
// [ 9: 0] WR scalelut_addr.                            Default 0.
#define HEVC_IQIT_SCALELUT_WR_ADDR                 ((0x2702  << 2) + 0xfe320000)
// [31:10] RD Reserved.                                 Default 0.
// [ 9: 0] RD scalelut_addr.                            Default 0.
#define HEVC_IQIT_SCALELUT_RD_ADDR                 ((0x2703  << 2) + 0xfe320000)
// [ 7: 0] RW LUT data.
#define HEVC_IQIT_SCALELUT_DATA                    ((0x2704  << 2) + 0xfe320000)
//---------------------------------------------------
// tab_idx [2:0] -
//    0-5 use custom table index
//    6 - reserved
//    7 - use default table
//---------------------------------------------------
// [22:20] 4x4 tab 5
// [   19] reserved
// [18:16] 4x4 tab 4
// [   15] reserved
// [14:12] 4x4 tab 3
// [   11] reserved
// [10: 8] 4x4 tab 2
// [    7] reserved
// [ 6: 4] 4x4 tab 1
// [    3] reserved
// [ 2: 0] 4x4 tab 0
#define HEVC_IQIT_SCALELUT_IDX_4                   ((0x2705  << 2) + 0xfe320000)
// [22:20] 8x8 tab 5
// [   19] reserved
// [18:16] 8x8 tab 4
// [   15] reserved
// [14:12] 8x8 tab 3
// [   11] reserved
// [10: 8] 8x8 tab 2
// [    7] reserved
// [ 6: 4] 8x8 tab 1
// [    3] reserved
// [ 2: 0] 8x8 tab 0
#define HEVC_IQIT_SCALELUT_IDX_8                   ((0x2706  << 2) + 0xfe320000)
// [   31] reserved
// [30:28] 32x32 tab 1
// [   27] reserved
// [26:24] 32x32 tab 0
// [   23] reserved
// [22:20] 16x16 tab 5
// [   19] reserved
// [18:16] 16x16 tab 4
// [   15] reserved
// [14:12] 16x16 tab 3
// [   11] reserved
// [10: 8] 16x16 tab 2
// [    7] reserved
// [ 6: 4] 16x16 tab 1
// [    3] reserved
// [ 2: 0] 16x16 tab 0
#define HEVC_IQIT_SCALELUT_IDX_16_32               ((0x2707  << 2) + 0xfe320000)
// [ 8: 2] R  tuinfo_fifo_cnt.
// [    1] R  fifo_has_room.
// [    0] R  mem_init_done.
#define HEVC_IQIT_STAT_GEN0                        ((0x2708  << 2) + 0xfe320000)
// [   23] RW cntl_qp_cr_valid.
// [21:16] RW cntl_qp_cr.
// [   15] RW cntl_qp_cb_valid.
// [13: 8] RW cntl_qp_cb.
// [    7] RW cntl_qp_y_valid.
// [ 5: 0] RW cntl_qp_y.
#define HEVC_QP_WRITE                              ((0x2709  << 2) + 0xfe320000)
// [31:30] R  ipp_size.
// [28:24] R  ipp_mem_ptr.
// [23:22] R  itr2_size.
// [20:16] R  itr2_mem_ptr.
// [15:14] R  itr1_size.
// [12: 8] R  itr1_mem_ptr.
// [ 7: 6] R  iq_size.
// [ 4: 0] R  iq_mem_ptr.
#define HEVC_IQIT_STAT_GEN1                        ((0x270a  << 2) + 0xfe320000)
// [ 5: 4] RW cntl_bitdepth_c. 0=8-bit; 1=9-bit; 2=10-bit.
// [ 1: 0] RW cntl_bitdepth_y. 0=8-bit; 1=9-bit; 2=10-bit.
#define HEVC_IQIT_BITDEPTH                         ((0x270b  << 2) + 0xfe320000)
// [   10] R  ipp_active.
// [    9] R  itr2_active.
// [    8] R  itr1_active.
// [ 5: 0] R  mem_spare_num.
#define HEVC_IQIT_STAT_GEN2                        ((0x270c  << 2) + 0xfe320000)
#define HEVC_IQIT_AVS2_WQP_0123                    ((0x270d  << 2) + 0xfe320000)
#define HEVC_IQIT_AVS2_WQP_45                      ((0x270e  << 2) + 0xfe320000)
#define HEVC_IQIT_AVS2_QP_DELTA                    ((0x270f  << 2) + 0xfe320000)
// bit[11]  -- mv_use_abs (only calculate abs)
// bit[10]  -- mv_use_simple_mode (every size count has same weight)
// bit[9]   -- use_simple_mode (every size count has same weight)
// bit[8]   -- reset_all_count // write only
// bit[7:5] Reserved
// bit[4:0] pic_quality_rd_idx
#define HEVC_PIC_QUALITY_CTRL                      ((0x2710  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- blk44_y_count // 4k will use 20 bits
//   1  -- qp_y_sum // 4k use 27 bits
//   2  -- intra_y_count // 4k use 20 bits
//   3  -- skipped_cu_y_count // 4k use 20 bits
//   4  -- coeff_zero_y_count // 4k use 20 bits
//   5  -- blk44_c_count // 4k will use 20 bits
//   6  -- qp_c_sum // 4k use 26 bits
//   7  -- intra_c_count // 4k use 20 bits
//   8  -- skipped_cu_c_count // 4k use 20 bits
//   9  -- coeff_zero_c_count // 4k use 20 bits
//  10  -- { 1'h0, qp_c_max[6:0], 1'h0, qp_c_min[6:0], 1'h0, qp_y_max[6:0], 1'h0, qp_y_min[6:0]}
//  11  -- blk44_mv_count
//  12  -- {mvy_L1_count[39:32], mvx_L1_count[39:32], mvy_L0_count[39:32], mvx_L0_count[39:32]}
//  13  -- mvx_L0_count[31:0]
//  14  -- mvy_L0_count[31:0]
//  15  -- mvx_L1_count[31:0]
//  16  -- mvy_L1_count[31:0]
//  17  -- {mvx_L0_max, mvx_L0_min} // format : {sign, abs[14:0]}
//  18  -- {mvy_L0_max, mvy_L0_min}
//  19  -- {mvx_L1_max, mvx_L1_min}
//  20  -- {mvy_L1_max, mvy_L1_min}
#define HEVC_PIC_QUALITY_DATA                      ((0x2711  << 2) + 0xfe320000)
// bit[15]  disable_ddr_r_count
// bit[14]  disable_ddr_ar_count
// bit[13]  disable_ddr_w_count
// bit[12]  disable_ddr_aw_count
// bit[11]  disable_dblk_puinfo_count
// bit[10]  disable_dblk_tuinfo_count
// bit[9]   disable_mpreg_imp_count
// bit[8:4] path_monitor_rd_idx
// bit[3:2] Reserved
// bit[1]   Clear all count
// bit[0]   Enable/Disable monitor
#define HEVC_PATH_MONITOR_CTRL                     ((0x2712  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- total_clock_count
//   1  -- parser_iqit_transfer_count
//   2  -- parser_iqit_wait_count
//   3  -- iqit_ipp_transfer_count
//   4  -- iqit_ipp_wait_count
//   5  -- dblk_ipp_transfer_count
//   6  -- dblk_ipp_wait_count
//   7  -- dblk_ow_transfer_count
//   8  -- dblk_ow_wait_count
//   9  -- ddr_transfer_count
//  10  -- ddr_wait_count
//  11  -- cmd_transfer_count
//  12  -- cmd_wait_count
//  13  -- {
//            interface_ready[15:0],
//            interface_valid[15:0]
//         }
//interface_ready <= {
//		    5'h0,
//		    imp_rdy_imp,
//		    dblk_tuinfo_ready,
//		    dblk_puinfo_ready,
//		    rready_axi_hs_b,
//		    arready_axi_hs_b,
//		    wready_axi_hs_b,
//		    awready_axi_hs_b,
//		    dblk_ow_ready,
//		    dblk_ipp_ready,
//		    iqit_ipp_ready,
//		    parser_iqit_ready
//                 };
//interface_valid <= {
//		    5'h0,
//		    imp_valid_imp,
//		    dblk_tuinfo_valid,
//		    dblk_puinfo_valid,
//		    rvalid_axi_hs_b,
//		    arvalid_axi_hs_b,
//		    wvalid_axi_hs_b,
//		    awvalid_axi_hs_b,
//		    dblk_ow_valid,
//		    dblk_ipp_valid,
//		    iqit_ipp_valid,
//		    parser_iqit_valid
//                 };
#define HEVC_PATH_MONITOR_DATA                     ((0x2713  << 2) + 0xfe320000)
#define HEVC_IQIT_CRC_0                            ((0x2714  << 2) + 0xfe320000)
#define HEVC_IQIT_STAT_GEN3                        ((0x2720  << 2) + 0xfe320000)
#define HEVC_IQIT_STAT_GEN4                        ((0x2721  << 2) + 0xfe320000)
#define HEVC_IQIT_STAT_GEN5                        ((0x2722  << 2) + 0xfe320000)
#define HEVC_IQIT_RES_CNT                          ((0x2723  << 2) + 0xfe320000)
// Added for VVC
//`define HEVC_IQIT_SCALELUT_IDX_2_VVC        8'h30
//`define HEVC_IQIT_SCALELUT_IDX_32_VVC       8'h31
//`define HEVC_IQIT_SCALELUT_IDX_64_VVC       8'h32
#define HEVC_IQIT_DEQUANT_CTRL2                    ((0x2733  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_HEADER          ((0x2734  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_SLICE           ((0x2735  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_1           ((0x2736  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_2           ((0x2737  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_3           ((0x2738  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_4           ((0x2739  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_5           ((0x273a  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_OFFSET_CHROMA_ADJ_6           ((0x273b  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_CHROMA_MAP_WADDR              ((0x273c  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_CHROMA_MAP_RADDR              ((0x273d  << 2) + 0xfe320000)
#define HEVC_IQIT_QP_CHROMA_MAP_DATA               ((0x273e  << 2) + 0xfe320000)
#define HEVC_IQIT_ERR_STATUS                       ((0x273f  << 2) + 0xfe320000)
#define HEVC_IQIT_DEQUANT_CTRL3                    ((0x2740  << 2) + 0xfe320000)
#define HEVC_IQIT_DEQUANT_CTRL4                    ((0x2741  << 2) + 0xfe320000)
#define HEVC_IQIT_DEQUANT_STEP_CALC                ((0x2742  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_0_PART0_LCEVC             ((0x2743  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_0_PART1_LCEVC             ((0x2744  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_0_PART2_LCEVC             ((0x2745  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_0_PART3_LCEVC             ((0x2746  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_1_PART0_LCEVC             ((0x2747  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_1_PART1_LCEVC             ((0x2748  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_1_PART2_LCEVC             ((0x2749  << 2) + 0xfe320000)
#define HEVC_IQIT_QM_LOQ_1_PART3_LCEVC             ((0x274a  << 2) + 0xfe320000)
// [31: 3] Reserved.                                        Default 0.
// [ 2: 0] LCEVC quant_matrix_coeff_addr for Host write.    Default 0.
#define HEVC_IQIT_QM_WADDR_LCEVC                   ((0x2750  << 2) + 0xfe320000)
// [31: 3] Reserved.                                        Default 0.
// [ 2: 0] LCEVC quant_matrix_coeff_addr for Host read.     Default 0.
#define HEVC_IQIT_QM_RADDR_LCEVC                   ((0x2751  << 2) + 0xfe320000)
// [31:24] quant_matrix_coeff for layer n
// [23:16] quant_matrix_coeff for layer n+1
// [15: 8] quant_matrix_coeff for layer n+2
// [ 7: 0] quant_matrix_coeff for layer n+3
#define HEVC_IQIT_QM_DATA_LCEVC                    ((0x2752  << 2) + 0xfe320000)
//
// Closing file:  hevc_iqit_regs.h
//
//------------------------------------------------------------------------------
//  DOS top-level register offset
//------------------------------------------------------------------------------
// -----------------------------------------------
// CBUS_BASE:  DOS_TOP_CBUS_BASE = 0x3f
// -----------------------------------------------
// [0]  reserved
// [1]  Reset Dos top level registers, except sw_reset0/1/2 which is only reset by external reset_n.
// [2]  VDEC1 Reset assist, mdec's CBUS
// [3]  VDEC1 Reset mdec's VLD
// [4]  VDEC1 Reset mdec's VLD
// [5]  VDEC1 Reset mdec's VLD
// [6]  VDEC1 Reset mdec's IQIDCT
// [7]  VDEC1 Reset mdec's MC
// [8]  VDEC1 Reset mdec's DBLK
// [9]  VDEC1 Reset mdec's PIC_DC
// [10] VDEC1 Reset mdec's Pscale
// [11] VDEC1 Reset vcpu's MCPU
// [12] VDEC1 Reset vcpu's CCPU
// [13] VDEC1 Reset mmc_pre_arb
#define DOS_SW_RESET0                              ((0x3f00  << 2) + 0xfe320000)
// [31:27] reserved
// [26] hcodec clk_en for henc assist
// [25:22] reserved
// [21] hcodec clk_en for henc qdct
// [20] hcodec clk_en for henc vlc
// [19] hcodec clk_en for assist and cbus
// [18] hcodec clk_en for ddr
// [17] hcodec clk_en for vcpu
// [16] hcodec clk_en for hdec assist
// [15] hcodec clk_en for hdec dblk
// [14] reserved
// [13] hcodec clk_en for hdec mc
// [12] hcodec clk_en for hdec pic_dc
// [11:10] reserved
// [9] vdec clk_en for vdec assist and cbus
// [8] vdec clk_en for ddr
// [7] vdec clk_en for vcpu
// [6] vdec clk_en for mdec vld
// [5] vdec clk_en for mdec psc
// [4] vdec clk_en for mdec pic_dc
// [3] vdec clk_en for mdec mc
// [2] vdec clk_en for mdec iqidct
// [1] vdec clk_en for mdec dblk
// [0] vdec clk_en for mdec assist
#define DOS_GCLK_EN0                               ((0x3f01  << 2) + 0xfe320000)
#define DOS_GEN_CTRL0                              ((0x3f02  << 2) + 0xfe320000)
#define DOS_APB_ERR_CTRL                           ((0x3f03  << 2) + 0xfe320000)
#define DOS_APB_ERR_STAT                           ((0x3f04  << 2) + 0xfe320000)
#define DOS_VDEC_INT_EN                            ((0x3f05  << 2) + 0xfe320000)
#define DOS_HCODEC_INT_EN                          ((0x3f06  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  HCODEC Reset assist, hdec's CBUS
// [3]  HCODEC Reset hdec's VLD
// [4]  HCODEC Reset hdec's VLD
// [5]  HCODEC Reset hdec's VLD
// [6]  HCODEC Reset hdec's IQIDCT
// [7]  HCODEC Reset hdec's MC
// [8]  HCODEC Reset hdec's DBLK
// [9]  HCODEC Reset hdec's PIC_DC
// [10] HCODEC Reset hdec's Pscale
// [11] HCODEC Reset vcpu's MCPU
// [12] HCODEC Reset vcpu's CCPU
// [13] HCODEC Reset mmc_pre_arb
// [14] HCODEC Reserved
// [15] HCODEC Reserved
// [16] HCODEC Reset henc's VLC
#define DOS_SW_RESET1                              ((0x3f07  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  VDEC2 Reset assist, mdec's CBUS
// [3]  VDEC2 Reset mdec's VLD
// [4]  VDEC2 Reset mdec's VLD
// [5]  VDEC2 Reset mdec's VLD
// [6]  VDEC2 Reset mdec's IQIDCT
// [7]  VDEC2 Reset mdec's MC
// [8]  VDEC2 Reset mdec's DBLK
// [9]  VDEC2 Reset mdec's PIC_DC
// [10] VDEC2 Reset mdec's Pscale
// [11] VDEC2 Reset vcpu's MCPU
// [12] VDEC2 Reset vcpu's CCPU
// [13] VDEC2 Reset mmc_pre_arb
#define DOS_SW_RESET2                              ((0x3f08  << 2) + 0xfe320000)
// [31:10] Reserved
// [9] vdec2 clk_en for assist and cbus.
// [8] vdec2 clk_en for ddr;
// [7] vdec2 clk_en for vcpu;
// [6] vdec2 clk_en for mdec vld
// [5] vdec2 clk_en for mdec psc
// [4] vdec2 clk_en for mdec pic_dc
// [3] vdec2 clk_en for mdec mc
// [2] vdec2 clk_en for mdec iqidct
// [1] vdec2 clk_en for mdec dblk
// [0] vdec2 clk_en for mdec assist
#define DOS_GCLK_EN1                               ((0x3f09  << 2) + 0xfe320000)
#define DOS_VDEC2_INT_EN                           ((0x3f0a  << 2) + 0xfe320000)
#define DOS_VDIN_LCNT                              ((0x3f0b  << 2) + 0xfe320000)
#define DOS_VDIN_FCNT                              ((0x3f0c  << 2) + 0xfe320000)
#define DOS_VDIN_CCTL                              ((0x3f0d  << 2) + 0xfe320000)
#define DOS_SCRATCH0                               ((0x3f10  << 2) + 0xfe320000)
#define DOS_SCRATCH1                               ((0x3f11  << 2) + 0xfe320000)
#define DOS_SCRATCH2                               ((0x3f12  << 2) + 0xfe320000)
#define DOS_SCRATCH3                               ((0x3f13  << 2) + 0xfe320000)
#define DOS_SCRATCH4                               ((0x3f14  << 2) + 0xfe320000)
#define DOS_SCRATCH5                               ((0x3f15  << 2) + 0xfe320000)
#define DOS_SCRATCH6                               ((0x3f16  << 2) + 0xfe320000)
#define DOS_SCRATCH7                               ((0x3f17  << 2) + 0xfe320000)
#define DOS_SCRATCH8                               ((0x3f18  << 2) + 0xfe320000)
#define DOS_SCRATCH9                               ((0x3f19  << 2) + 0xfe320000)
#define DOS_SCRATCH10                              ((0x3f1a  << 2) + 0xfe320000)
#define DOS_SCRATCH11                              ((0x3f1b  << 2) + 0xfe320000)
#define DOS_SCRATCH12                              ((0x3f1c  << 2) + 0xfe320000)
#define DOS_SCRATCH13                              ((0x3f1d  << 2) + 0xfe320000)
#define DOS_SCRATCH14                              ((0x3f1e  << 2) + 0xfe320000)
#define DOS_SCRATCH15                              ((0x3f1f  << 2) + 0xfe320000)
#define DOS_SCRATCH16                              ((0x3f20  << 2) + 0xfe320000)
#define DOS_SCRATCH17                              ((0x3f21  << 2) + 0xfe320000)
#define DOS_SCRATCH18                              ((0x3f22  << 2) + 0xfe320000)
#define DOS_SCRATCH19                              ((0x3f23  << 2) + 0xfe320000)
#define DOS_SCRATCH20                              ((0x3f24  << 2) + 0xfe320000)
#define DOS_SCRATCH21                              ((0x3f25  << 2) + 0xfe320000)
#define DOS_SCRATCH22                              ((0x3f26  << 2) + 0xfe320000)
#define DOS_SCRATCH23                              ((0x3f27  << 2) + 0xfe320000)
#define DOS_SCRATCH24                              ((0x3f28  << 2) + 0xfe320000)
#define DOS_SCRATCH25                              ((0x3f29  << 2) + 0xfe320000)
#define DOS_SCRATCH26                              ((0x3f2a  << 2) + 0xfe320000)
#define DOS_SCRATCH27                              ((0x3f2b  << 2) + 0xfe320000)
#define DOS_SCRATCH28                              ((0x3f2c  << 2) + 0xfe320000)
#define DOS_SCRATCH29                              ((0x3f2d  << 2) + 0xfe320000)
#define DOS_SCRATCH30                              ((0x3f2e  << 2) + 0xfe320000)
#define DOS_SCRATCH31                              ((0x3f2f  << 2) + 0xfe320000)
#define DOS_MEM_PD_VDEC                            ((0x3f30  << 2) + 0xfe320000)
#define DOS_MEM_PD_VDEC2                           ((0x3f31  << 2) + 0xfe320000)
#define DOS_MEM_PD_HCODEC                          ((0x3f32  << 2) + 0xfe320000)
#define DOS_MEM_PD_HEVC                            ((0x3f33  << 2) + 0xfe320000)
#define DOS_MEM_PD_HEVC_DBE                        ((0x3f3b  << 2) + 0xfe320000)
#define DOS_SW_RESET3                              ((0x3f34  << 2) + 0xfe320000)
#define DOS_GCLK_EN3                               ((0x3f35  << 2) + 0xfe320000)
#define DOS_HEVC_INT_EN                            ((0x3f36  << 2) + 0xfe320000)
#define DOS_SW_RESET4                              ((0x3f37  << 2) + 0xfe320000)
#define DOS_GCLK_EN4                               ((0x3f38  << 2) + 0xfe320000)
#define DOS_MEM_PD_WAVE420L                        ((0x3f39  << 2) + 0xfe320000)
#define DOS_WAVE420L_CNTL_STAT                     ((0x3f3a  << 2) + 0xfe320000)
// bit[31]    mcrcc_stall_en
// bit[30:28] Reserved
// bit[27:20] target_canvas
// bit[19:10] target_mby
// bit[ 9: 0] target_mbx
#define DOS_VDEC_MCRCC_STALL_CTRL                  ((0x3f40  << 2) + 0xfe320000)
#define DOS_VDEC_MCRCC_STALL2_CTRL                 ((0x3f42  << 2) + 0xfe320000)
#define DOS_VDEC2_MCRCC_STALL_CTRL                 ((0x3f41  << 2) + 0xfe320000)
#define DOS_VDEC2_MCRCC_STALL2_CTRL                ((0x3f43  << 2) + 0xfe320000)
#define DOS_MEM_PD_HEVC2                           ((0x3f44  << 2) + 0xfe320000)
#define DOS_HEVC2_INT_EN                           ((0x3f45  << 2) + 0xfe320000)
// bit[1] s_clk off
// bit[0] m_clk off
#define DOS_CFG_CMPIF_BRIDGE                       ((0x3f48  << 2) + 0xfe320000)
// bit[31]    cfg_stall_en
// bit[30]    co_mv_stall_en
// bit[29]    cfg_stall_force
// bit[28:24] reserved
// bit[23:12] cfg_stall_tilestrt_ctb_y
// bit[11: 0] cfg_stall_tilestrt_ctb_x
#define DOS_HEVC_STALL_START                       ((0x3f50  << 2) + 0xfe320000)
// bit[31:24] cfg_stall_canvas
// bit[23:12] cfg_stall_tileend_ctb_y
// bit[11: 0] cfg_stall_tileend_ctb_x
#define DOS_HEVC_STALL_END                         ((0x3f51  << 2) + 0xfe320000)
// bit[31:24] reserved
// bit[23:12] cfg_stall_ctb_y
// bit[11: 0] cfg_stall_ctb_x
#define DOS_HEVC_STALL_POSITION                    ((0x3f52  << 2) + 0xfe320000)
// bit[31]    cfg_stall_en
// bit[30]    co_mv_stall_en
// bit[29]    cfg_stall_force
// bit[28:24] reserved
// bit[23:12] cfg_stall_tilestrt_ctb_y
// bit[11: 0] cfg_stall_tilestrt_ctb_x
#define DOS_HEVC2_STALL_START                      ((0x3f53  << 2) + 0xfe320000)
// bit[31:24] cfg_stall_canvas
// bit[23:12] cfg_stall_tileend_ctb_y
// bit[11: 0] cfg_stall_tileend_ctb_x
#define DOS_HEVC2_STALL_END                        ((0x3f54  << 2) + 0xfe320000)
// bit[31:24] reserved
// bit[23:12] cfg_stall_ctb_y
// bit[11: 0] cfg_stall_ctb_x
#define DOS_HEVC2_STALL_POSITION                   ((0x3f55  << 2) + 0xfe320000)
#define HEVC_CORE_ENABLE                           ((0x3f56  << 2) + 0xfe320000)
#define DOS_SECURE_CTL_INDEX                       ((0x3f80  << 2) + 0xfe320000)
#define DOS_SECURE_CTL_DATA                        ((0x3f81  << 2) + 0xfe320000)
#define DOS_SECURE_REG_NULL                        ((0x3f82  << 2) + 0xfe320000)
//bit[31] - Enable
//bit[30:16] - max height
//bit[15:0] - max
#define DOS_VDEC_WR_MAX_SIZE_CTL                   ((0x3f84  << 2) + 0xfe320000)
#define DOS_VDEC_DW_MAX_SIZE_CTL                   ((0x3f85  << 2) + 0xfe320000)
#define DOS_HEVC_WR_MAX_SIZE_CTL                   ((0x3f86  << 2) + 0xfe320000)
#define DOS_HEVC_DW_MAX_SIZE_CTL                   ((0x3f87  << 2) + 0xfe320000)
#define DOS_HEVC_TW_MAX_SIZE_CTL                   ((0x3f88  << 2) + 0xfe320000)
#define DOS_HEVC_TW_MAX_SIZE_CTL1                  ((0x3f89  << 2) + 0xfe320000)
#define DOS_HEVC_WR_MAX_SIZE_CTL1                  ((0x3f8a  << 2) + 0xfe320000)
#define DOS_HEVC_DW_MAX_SIZE_CTL1                  ((0x3f8b  << 2) + 0xfe320000)
#define DOS_HEVC_SECURE_RESERVED                   ((0x3f8c  << 2) + 0xfe320000)
// Bit[3:0] - axi_id_map_index (auto increase when read/write)
#define DOS_AXI_ID_MAP_INDEX                       ((0x3f8d  << 2) + 0xfe320000)
// axi_id_map_index :
//   0 -  bit [7:0]   vdec_axi_id_0_rd
//        bit [15:8]  vdec_axi_id_1_rd
//        bit [23:16] vdec_axi_id_2_rd
//        bit [31:24] vdec_axi_id_3_rd
//   1 -  bit [7:0]   vdec_axi_id_4_rd
//        bit [15:8]  vdec_axi_id_5_rd
//        bit [23:16] vdec_axi_id_6_rd
//        bit [30:24] reserved
//        bit [31]    vdec_lockdown_rd
//   2 -  bit [7:0]   vdec_axi_id_0_wr
//        bit [15:8]  vdec_axi_id_1_wr
//        bit [23:16] vdec_axi_id_2_wr
//        bit [31:24] vdec_axi_id_3_wr
//   3 -  bit [7:0]   vdec_axi_id_4_wr
//        bit [15:8]  vdec_axi_id_5_wr
//        bit [23:16] vdec_axi_id_6_wr
//        bit [30:24] reserved
//        bit [31]    vdec_lockdown_wr
//   4 -  bit [7:0]   hevc_f_axi_id_0_rd
//        bit [15:8]  hevc_f_axi_id_1_rd
//        bit [23:16] hevc_f_axi_id_2_rd
//        bit [31:24] hevc_f_axi_id_3_rd
//   5 -  bit [7:0]   hevc_f_axi_id_4_rd
//        bit [15:8]  hevc_f_axi_id_5_rd
//        bit [23:16] hevc_f_axi_id_6_rd
//        bit [30:24] reserved
//        bit [31]    hevc_f_lockdown_rd
//   6 -  bit [7:0]   hevc_f_axi_id_0_wr
//        bit [15:8]  hevc_f_axi_id_1_wr
//        bit [23:16] hevc_f_axi_id_2_wr
//        bit [31:24] hevc_f_axi_id_3_wr
//   7 -  bit [7:0]   hevc_f_axi_id_4_wr
//        bit [15:8]  hevc_f_axi_id_5_wr
//        bit [23:16] hevc_f_axi_id_6_wr
//        bit [30:24] reserved
//        bit [31]    hevc_f_lockdown_wr
//   8 -  bit [7:0]   hevc_b_axi_id_0_rd
//        bit [15:8]  hevc_b_axi_id_1_rd
//        bit [23:16] hevc_b_axi_id_2_rd
//        bit [31:24] hevc_b_axi_id_3_rd
//   9 -  bit [7:0]   hevc_b_axi_id_4_rd
//        bit [15:8]  hevc_b_axi_id_5_rd
//        bit [23:16] hevc_b_axi_id_6_rd
//        bit [30:24] reserved
//        bit [31]    hevc_b_lockdown_rd
//  10 -  bit [7:0]   hevc_b_axi_id_0_wr
//        bit [15:8]  hevc_b_axi_id_1_wr
//        bit [23:16] hevc_b_axi_id_2_wr
//        bit [31:24] hevc_b_axi_id_3_wr
//  11 -  bit [7:0]   hevc_b_axi_id_4_wr
//        bit [15:8]  hevc_b_axi_id_5_wr
//        bit [23:16] hevc_b_axi_id_6_wr
//        bit [30:24] reserved
//        bit [31]    hevc_b_lockdown_wr
//  12 -  bit [7:0]   hcodec_axi_id_0_rd
//        bit [15:8]  hcodec_axi_id_1_rd
//        bit [23:16] hcodec_axi_id_2_rd
//        bit [31:24] hcodec_axi_id_3_rd
//  13 -  bit [7:0]   hcodec_axi_id_4_rd
//        bit [15:8]  hcodec_axi_id_5_rd
//        bit [23:16] hcodec_axi_id_6_rd
//        bit [30:24] reserved
//        bit [31]    hcodec_lockdown_rd
//  14 -  bit [7:0]   hcodec_axi_id_0_wr
//        bit [15:8]  hcodec_axi_id_1_wr
//        bit [23:16] hcodec_axi_id_2_wr
//        bit [31:24] hcodec_axi_id_3_wr
//  15 -  bit [7:0]   hcodec_axi_id_4_wr
//        bit [15:8]  hcodec_axi_id_5_wr
//        bit [23:16] hcodec_axi_id_6_wr
//        bit [30:24] reserved
//        bit [31]    hcodec_lockdown_wr
#define DOS_AXI_ID_MAP_DATA                        ((0x3f8e  << 2) + 0xfe320000)
#define DOS_HEVC_PATH_CTL                          ((0x3f8f  << 2) + 0xfe320000)
//======================================
//  CPU Assist module
//
//======================================
#define ASSIST_AMR_SCRATCH0                        ((0x3f60  << 2) + 0xfe320000)
#define ASSIST_AMR_SCRATCH1                        ((0x3f61  << 2) + 0xfe320000)
#define ASSIST_AMR_SCRATCH2                        ((0x3f62  << 2) + 0xfe320000)
#define ASSIST_AMR_SCRATCH3                        ((0x3f63  << 2) + 0xfe320000)
#define ASSIST_SPARE16_REG1                        ((0x3f64  << 2) + 0xfe320000)
#define ASSIST_SPARE16_REG2                        ((0x3f65  << 2) + 0xfe320000)
#define ASSIST_SPARE8_REG1                         ((0x3f66  << 2) + 0xfe320000)
#define ASSIST_SPARE8_REG2                         ((0x3f67  << 2) + 0xfe320000)
#define ASSIST_SPARE8_REG3                         ((0x3f68  << 2) + 0xfe320000)
#define AC3_CTRL_REG1                              ((0x3f69  << 2) + 0xfe320000)
#define AC3_CTRL_REG2                              ((0x3f6a  << 2) + 0xfe320000)
#define AC3_CTRL_REG3                              ((0x3f6b  << 2) + 0xfe320000)
#define AC3_CTRL_REG4                              ((0x3f6c  << 2) + 0xfe320000)
#define ASSIST_GEN_CNTL                            ((0x3f6d  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX0_IRQ_REG                    ((0x3f70  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX0_CLR_REG                    ((0x3f71  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX0_MASK                       ((0x3f72  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX0_FIQ_SEL                    ((0x3f73  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX1_IRQ_REG                    ((0x3f74  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX1_CLR_REG                    ((0x3f75  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX1_MASK                       ((0x3f76  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX1_FIQ_SEL                    ((0x3f77  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX2_IRQ_REG                    ((0x3f78  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX2_CLR_REG                    ((0x3f79  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX2_MASK                       ((0x3f7a  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX2_FIQ_SEL                    ((0x3f7b  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX3_IRQ_REG                    ((0x3f7c  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX3_CLR_REG                    ((0x3f7d  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX3_MASK                       ((0x3f7e  << 2) + 0xfe320000)
#define EE_ASSIST_MBOX3_FIQ_SEL                    ((0x3f7f  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HEVC_F_WR                 ((0x3f95  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HEVC_B_WR                 ((0x3f96  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HEVC_F_RD                 ((0x3f99  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HEVC_B_RD                 ((0x3f9a  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_VDEC_RD                   ((0x3f9b  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_VDEC_WR                   ((0x3f97  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HCODEC_WR                 ((0x3f98  << 2) + 0xfe320000)
#define DOS_SECURE_REMAP_HCODEC_RD                 ((0x3f9c  << 2) + 0xfe320000)
#define DOS_URGENT_HEVC_QOS                        ((0x3fa3  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV1_H                ((0x3fa4  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV1_L                ((0x3fa5  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV1_H                ((0x3fa6  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV1_L                ((0x3fa7  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV2_H                ((0x3fa8  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV2_L                ((0x3fa9  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV2_H                ((0x3faa  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV2_L                ((0x3fab  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV3_H                ((0x3fac  << 2) + 0xfe320000)
#define DOS_AWURGENT_HEVC_MAP_LV3_L                ((0x3fad  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV3_H                ((0x3fae  << 2) + 0xfe320000)
#define DOS_ARURGENT_HEVC_MAP_LV3_L                ((0x3faf  << 2) + 0xfe320000)
//
// Closing file:  ./dos_param.h
//
//
// Reading file:  mdec_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_MDEC_CBUS_BASE = 0x15
// -----------------------------------------------
#define HCODEC_MC_CTRL_REG                         ((0x1500  << 2) + 0xfe320000)
#define HCODEC_MC_MB_INFO                          ((0x1501  << 2) + 0xfe320000)
#define HCODEC_MC_PIC_INFO                         ((0x1502  << 2) + 0xfe320000)
#define HCODEC_MC_HALF_PEL_ONE                     ((0x1503  << 2) + 0xfe320000)
#define HCODEC_MC_HALF_PEL_TWO                     ((0x1504  << 2) + 0xfe320000)
#define HCODEC_POWER_CTL_MC                        ((0x1505  << 2) + 0xfe320000)
#define HCODEC_MC_CMD                              ((0x1506  << 2) + 0xfe320000)
#define HCODEC_MC_CTRL0                            ((0x1507  << 2) + 0xfe320000)
#define HCODEC_MC_PIC_W_H                          ((0x1508  << 2) + 0xfe320000)
#define HCODEC_MC_STATUS0                          ((0x1509  << 2) + 0xfe320000)
#define HCODEC_MC_STATUS1                          ((0x150a  << 2) + 0xfe320000)
#define HCODEC_MC_CTRL1                            ((0x150b  << 2) + 0xfe320000)
#define HCODEC_MC_MIX_RATIO0                       ((0x150c  << 2) + 0xfe320000)
#define HCODEC_MC_MIX_RATIO1                       ((0x150d  << 2) + 0xfe320000)
#define HCODEC_MC_DP_MB_XY                         ((0x150e  << 2) + 0xfe320000)
#define HCODEC_MC_OM_MB_XY                         ((0x150f  << 2) + 0xfe320000)
#define HCODEC_PSCALE_RST                          ((0x1510  << 2) + 0xfe320000)
#define HCODEC_PSCALE_CTRL                         ((0x1511  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICI_W                       ((0x1512  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICI_H                       ((0x1513  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICO_W                       ((0x1514  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICO_H                       ((0x1515  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICO_START_X                 ((0x1516  << 2) + 0xfe320000)
#define HCODEC_PSCALE_PICO_START_Y                 ((0x1517  << 2) + 0xfe320000)
#define HCODEC_PSCALE_DUMMY                        ((0x1518  << 2) + 0xfe320000)
#define HCODEC_PSCALE_FILT0_COEF0                  ((0x1519  << 2) + 0xfe320000)
#define HCODEC_PSCALE_FILT0_COEF1                  ((0x151a  << 2) + 0xfe320000)
#define HCODEC_PSCALE_CMD_CTRL                     ((0x151b  << 2) + 0xfe320000)
#define HCODEC_PSCALE_CMD_BLK_X                    ((0x151c  << 2) + 0xfe320000)
#define HCODEC_PSCALE_CMD_BLK_Y                    ((0x151d  << 2) + 0xfe320000)
#define HCODEC_PSCALE_STATUS                       ((0x151e  << 2) + 0xfe320000)
#define HCODEC_PSCALE_BMEM_ADDR                    ((0x151f  << 2) + 0xfe320000)
#define HCODEC_PSCALE_BMEM_DAT                     ((0x1520  << 2) + 0xfe320000)
#define HCODEC_PSCALE_DRAM_BUF_CTRL                ((0x1521  << 2) + 0xfe320000)
#define HCODEC_PSCALE_MCMD_CTRL                    ((0x1522  << 2) + 0xfe320000)
#define HCODEC_PSCALE_MCMD_XSIZE                   ((0x1523  << 2) + 0xfe320000)
#define HCODEC_PSCALE_MCMD_YSIZE                   ((0x1524  << 2) + 0xfe320000)
#define HCODEC_PSCALE_RBUF_START_BLKX              ((0x1525  << 2) + 0xfe320000)
#define HCODEC_PSCALE_RBUF_START_BLKY              ((0x1526  << 2) + 0xfe320000)
//`define PSCALE_RBUF_MB_WIDTH   8'h27
#define HCODEC_PSCALE_PICO_SHIFT_XY                ((0x1528  << 2) + 0xfe320000)
#define HCODEC_PSCALE_CTRL1                        ((0x1529  << 2) + 0xfe320000)
//Bit 15, wmask enable
//Bit 14:13, filt0 srckey_less,
//Bit 12:11, filt1 srckey_less, in the case of the interpolated data is equal distance to
//key data and normal data, 00: select normal data, 01: select right data, 10: select key data
//Bit 10:9, srckey mode, 00: equal, 01: less than or equal, 10: great than or equal
//Bit 8, src key enable
//Bit 7:0, y src key
#define HCODEC_PSCALE_SRCKEY_CTRL0                 ((0x152a  << 2) + 0xfe320000)
//Bit 15:8, cb src key
//Bit 7:0, cr src key
#define HCODEC_PSCALE_SRCKEY_CTRL1                 ((0x152b  << 2) + 0xfe320000)
//Bit 22:16 canvas_rd_addr2
//Bit 14:8 canvas_rd_addr1
//Bit 6:0 canvas_rd_addr1
#define HCODEC_PSCALE_CANVAS_RD_ADDR               ((0x152c  << 2) + 0xfe320000)
//Bit 22:16 canvas_wr_addr2
//Bit 14:8 canvas_wr_addr1
//Bit 6:0 canvas_wr_addr1
#define HCODEC_PSCALE_CANVAS_WR_ADDR               ((0x152d  << 2) + 0xfe320000)
//bit 13:8 pscale thread ID and token
//bit 7 disable write response count adding to busy bit
//bit 5:0  pscale prearbiter burst num
#define HCODEC_PSCALE_CTRL2                        ((0x152e  << 2) + 0xfe320000)
//   31 - use_omem_mb_xy_auto
//23:16 - omem_max_mb_x
//15:8  - omem_mb_y_auto
// 7:0  - omem_mb_x_auto
#define HCODEC_HDEC_MC_OMEM_AUTO                   ((0x1530  << 2) + 0xfe320000)
#define HCODEC_HDEC_MC_MBRIGHT_IDX                 ((0x1531  << 2) + 0xfe320000)
#define HCODEC_HDEC_MC_MBRIGHT_RD                  ((0x1532  << 2) + 0xfe320000)
// crc check
#define HCODEC_VDEC_MC_CRC_CTL                     ((0x1533  << 2) + 0xfe320000)
#define HCODEC_VDEC_MC_CRC_SEED                    ((0x1534  << 2) + 0xfe320000)
#define HCODEC_VDEC_MC_CRC                         ((0x1535  << 2) + 0xfe320000)
#define HCODEC_VDEC_DBLK_CRC_CTL                   ((0x1536  << 2) + 0xfe320000)
#define HCODEC_VDEC_DBLK_CRC_SEED                  ((0x1537  << 2) + 0xfe320000)
#define HCODEC_VDEC_DBLK_CRC                       ((0x1538  << 2) + 0xfe320000)
#define HCODEC_VDEC_PICDC_EXTIF_CRC_CTL            ((0x1539  << 2) + 0xfe320000)
#define HCODEC_VDEC_PICDC_EXTIF_CRC_SEED           ((0x153a  << 2) + 0xfe320000)
#define HCODEC_VDEC_PICDC_EXTIF_CRC                ((0x153b  << 2) + 0xfe320000)
#define HCODEC_VDEC_PSC_IQITCAV_CRC_CTL            ((0x153c  << 2) + 0xfe320000)
#define HCODEC_VDEC_PSC_IQITCAV_CRC_SEED           ((0x153d  << 2) + 0xfe320000)
#define HCODEC_VDEC_PSC_IQITCAV_CRC                ((0x153e  << 2) + 0xfe320000)
#define HCODEC_MC_MPORT_CTRL                       ((0x1540  << 2) + 0xfe320000)
#define HCODEC_MC_MPORT_DAT                        ((0x1541  << 2) + 0xfe320000)
#define HCODEC_MC_WT_PRED_CTRL                     ((0x1542  << 2) + 0xfe320000)
#define HCODEC_MC_MBBOT_ST_EVEN_ADDR               ((0x1544  << 2) + 0xfe320000)
#define HCODEC_MC_MBBOT_ST_ODD_ADDR                ((0x1545  << 2) + 0xfe320000)
#define HCODEC_MC_DPDN_MB_XY                       ((0x1546  << 2) + 0xfe320000)
#define HCODEC_MC_OMDN_MB_XY                       ((0x1547  << 2) + 0xfe320000)
#define HCODEC_MC_HCMDBUF_H                        ((0x1548  << 2) + 0xfe320000)
#define HCODEC_MC_HCMDBUF_L                        ((0x1549  << 2) + 0xfe320000)
#define HCODEC_MC_HCMD_H                           ((0x154a  << 2) + 0xfe320000)
#define HCODEC_MC_HCMD_L                           ((0x154b  << 2) + 0xfe320000)
#define HCODEC_MC_IDCT_DAT                         ((0x154c  << 2) + 0xfe320000)
#define HCODEC_MC_CTRL_GCLK_CTRL                   ((0x154d  << 2) + 0xfe320000)
#define HCODEC_MC_OTHER_GCLK_CTRL                  ((0x154e  << 2) + 0xfe320000)
//Bit 29:24, mbbot thread ID and token
//Bit 21:16, mc read/write thread ID and token
//Bit 13:8,  mbbot pre-arbiter burst number
//Bit 5:0,   mc pre-arbiter burst number
#define HCODEC_MC_CTRL2                            ((0x154f  << 2) + 0xfe320000)
// `define DBLK_QUANT            8'h76 // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define ANC1_CANVAS_ADDR      8'h80
//`define ANC2_CANVAS_ADDR      8'h81
//`define REC_CANVAS_ADDR       8'h89
//`define MDEC_PIC_W          8'h8c
//`define MDEC_PIC_H          8'h8d
// mdec_pic_dc_mux_ctrl[31]  -- mcr_hevc_mode
#define HCODEC_MDEC_PIC_DC_MUX_CTRL                ((0x158d  << 2) + 0xfe320000)
#define HCODEC_MDEC_PIC_DC_CTRL                    ((0x158e  << 2) + 0xfe320000)
#define HCODEC_MDEC_PIC_DC_STATUS                  ((0x158f  << 2) + 0xfe320000)
#define HCODEC_ANC0_CANVAS_ADDR                    ((0x1590  << 2) + 0xfe320000)
#define HCODEC_ANC1_CANVAS_ADDR                    ((0x1591  << 2) + 0xfe320000)
#define HCODEC_ANC2_CANVAS_ADDR                    ((0x1592  << 2) + 0xfe320000)
#define HCODEC_ANC3_CANVAS_ADDR                    ((0x1593  << 2) + 0xfe320000)
#define HCODEC_ANC4_CANVAS_ADDR                    ((0x1594  << 2) + 0xfe320000)
#define HCODEC_ANC5_CANVAS_ADDR                    ((0x1595  << 2) + 0xfe320000)
#define HCODEC_ANC6_CANVAS_ADDR                    ((0x1596  << 2) + 0xfe320000)
#define HCODEC_ANC7_CANVAS_ADDR                    ((0x1597  << 2) + 0xfe320000)
#define HCODEC_ANC8_CANVAS_ADDR                    ((0x1598  << 2) + 0xfe320000)
#define HCODEC_ANC9_CANVAS_ADDR                    ((0x1599  << 2) + 0xfe320000)
#define HCODEC_ANC10_CANVAS_ADDR                   ((0x159a  << 2) + 0xfe320000)
#define HCODEC_ANC11_CANVAS_ADDR                   ((0x159b  << 2) + 0xfe320000)
#define HCODEC_ANC12_CANVAS_ADDR                   ((0x159c  << 2) + 0xfe320000)
#define HCODEC_ANC13_CANVAS_ADDR                   ((0x159d  << 2) + 0xfe320000)
#define HCODEC_ANC14_CANVAS_ADDR                   ((0x159e  << 2) + 0xfe320000)
#define HCODEC_ANC15_CANVAS_ADDR                   ((0x159f  << 2) + 0xfe320000)
#define HCODEC_ANC16_CANVAS_ADDR                   ((0x15a0  << 2) + 0xfe320000)
#define HCODEC_ANC17_CANVAS_ADDR                   ((0x15a1  << 2) + 0xfe320000)
#define HCODEC_ANC18_CANVAS_ADDR                   ((0x15a2  << 2) + 0xfe320000)
#define HCODEC_ANC19_CANVAS_ADDR                   ((0x15a3  << 2) + 0xfe320000)
#define HCODEC_ANC20_CANVAS_ADDR                   ((0x15a4  << 2) + 0xfe320000)
#define HCODEC_ANC21_CANVAS_ADDR                   ((0x15a5  << 2) + 0xfe320000)
#define HCODEC_ANC22_CANVAS_ADDR                   ((0x15a6  << 2) + 0xfe320000)
#define HCODEC_ANC23_CANVAS_ADDR                   ((0x15a7  << 2) + 0xfe320000)
#define HCODEC_ANC24_CANVAS_ADDR                   ((0x15a8  << 2) + 0xfe320000)
#define HCODEC_ANC25_CANVAS_ADDR                   ((0x15a9  << 2) + 0xfe320000)
#define HCODEC_ANC26_CANVAS_ADDR                   ((0x15aa  << 2) + 0xfe320000)
#define HCODEC_ANC27_CANVAS_ADDR                   ((0x15ab  << 2) + 0xfe320000)
#define HCODEC_ANC28_CANVAS_ADDR                   ((0x15ac  << 2) + 0xfe320000)
#define HCODEC_ANC29_CANVAS_ADDR                   ((0x15ad  << 2) + 0xfe320000)
#define HCODEC_ANC30_CANVAS_ADDR                   ((0x15ae  << 2) + 0xfe320000)
#define HCODEC_ANC31_CANVAS_ADDR                   ((0x15af  << 2) + 0xfe320000)
#define HCODEC_DBKR_CANVAS_ADDR                    ((0x15b0  << 2) + 0xfe320000)
#define HCODEC_DBKW_CANVAS_ADDR                    ((0x15b1  << 2) + 0xfe320000)
#define HCODEC_REC_CANVAS_ADDR                     ((0x15b2  << 2) + 0xfe320000)
//28:24, read/write, current canvas idx, used in h264 only now
//23:0, read only, current canvas address, 23:16, Cr canvas addr, 15:8, Cb canvas addr, 7:0, Y  canvas addr
#define HCODEC_CURR_CANVAS_CTRL                    ((0x15b3  << 2) + 0xfe320000)
#define HCODEC_MDEC_PIC_DC_THRESH                  ((0x15b8  << 2) + 0xfe320000)
#define HCODEC_MDEC_PICR_BUF_STATUS                ((0x15b9  << 2) + 0xfe320000)
#define HCODEC_MDEC_PICW_BUF_STATUS                ((0x15ba  << 2) + 0xfe320000)
#define HCODEC_MCW_DBLK_WRRSP_CNT                  ((0x15bb  << 2) + 0xfe320000)
#define HCODEC_MC_MBBOT_WRRSP_CNT                  ((0x15bc  << 2) + 0xfe320000)
#define HCODEC_MDEC_PICW_BUF2_STATUS               ((0x15bd  << 2) + 0xfe320000)
#define HCODEC_WRRSP_FIFO_PICW_DBK                 ((0x15be  << 2) + 0xfe320000)
#define HCODEC_WRRSP_FIFO_PICW_MC                  ((0x15bf  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_0                        ((0x15c0  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_1                        ((0x15c1  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_2                        ((0x15c2  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_3                        ((0x15c3  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_4                        ((0x15c4  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_5                        ((0x15c5  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_6                        ((0x15c6  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_7                        ((0x15c7  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_8                        ((0x15c8  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_9                        ((0x15c9  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_A                        ((0x15ca  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_B                        ((0x15cb  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_C                        ((0x15cc  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_D                        ((0x15cd  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_E                        ((0x15ce  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_F                        ((0x15cf  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_G                        ((0x15d0  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_H                        ((0x15d1  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_I                        ((0x15d2  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_J                        ((0x15d3  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_K                        ((0x15d4  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_L                        ((0x15d5  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_M                        ((0x15d6  << 2) + 0xfe320000)
#define HCODEC_AV_SCRATCH_N                        ((0x15d7  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_co_mb
// bit[21:16] A_id_co_mb
// bit[11:0] wrrsp_count_co_mb
#define HCODEC_WRRSP_CO_MB                         ((0x15d8  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_dcac
// bit[21:16] A_id_dcac
// bit[11:0] wrrsp_count_dcac
#define HCODEC_WRRSP_DCAC                          ((0x15d9  << 2) + 0xfe320000)
// bit[11:0] wrrsp_count_vld
#define HCODEC_WRRSP_VLD                           ((0x15da  << 2) + 0xfe320000)
// doublew_cfg0[0];     //       Second Channel Enable, 1:Enable 0:Disable
// doublew_cfg0[3:1];   // [2:0] Endian Control for Luma
// doublew_cfg0[5:4];   // [1:0] Pixel sel by horizontal, 0x:1/2 10:left 11:right
// doublew_cfg0[7:6];   // [1:0] Pixel sel by vertical,   0x:1/2 10:up 11:down
// doublew_cfg0[8];     //       Size by horizontal, 0:original size 1: 1/2 shrunken size
// doublew_cfg0[9];     //       Size by vertical,   0:original size 1: 1/2 shrunken size
// doublew_cfg0[10];    //       1:Round 0:Truncation
// doublew_cfg0[11];    //       DMA Urgent
// doublew_cfg0[17:12]; // [5:0] DMA Burst Number
// doublew_cfg0[23:18]; // [5:0] DMA ID
// doublew_cfg0[26:24]; // [2:0] Endian Control for Chroma
// doublew_cfg0[27];    //       Source from, 1:MCW 0:DBLK
// doublew_cfg0[29:28]; // [1:0] 0x:select both top and bottom 10:select top 11:select bottom
// doublew_cfg0[30];    //       0:no merge 1:automatic merge
// doublew_cfg0[31];    //       0:Y addr no change 1:Y addr divided to half
#define HCODEC_MDEC_DOUBLEW_CFG0                   ((0x15db  << 2) + 0xfe320000)
// doublew_cfg1[7:0];   // [7:0] DMA Canvas Address for Luma
// doublew_cfg1[15:8];  // [7:0] DMA Canvas Address for Chroma
// doublew_cfg1[16];    //       Disable 1st Write -
// doublew_cfg1[17];    //       Reverse to original version -
// doublew_cfg1[18];    //       DMA Address Mode - 0:Canvas Mode 1:Non-Canvas Mode
#define HCODEC_MDEC_DOUBLEW_CFG1                   ((0x15dc  << 2) + 0xfe320000)
// doublew_cfg2[11:0];  //[11:0] vertical flip initial value
// doublew_cfg2[15];    //       vertical flip enable
// doublew_cfg2[24:16]; // [8:0] horizontal flip initial value
// doublew_cfg2[31];    //       horizontal flip enable
#define HCODEC_MDEC_DOUBLEW_CFG2                   ((0x15dd  << 2) + 0xfe320000)
// doublew_cfg3[31:0];  //[31:0] non-canvas start address for Luma -
#define HCODEC_MDEC_DOUBLEW_CFG3                   ((0x15de  << 2) + 0xfe320000)
// doublew_cfg4[31:0];  //[31:0] non-canvas start address for Chroma -
#define HCODEC_MDEC_DOUBLEW_CFG4                   ((0x15df  << 2) + 0xfe320000)
// doublew_cfg5[12:0];  //[12:0] non-canvas picture width for Luma -
// doublew_cfg5[28:16]; //[12:0] non-canvas picture width for Chroma -
#define HCODEC_MDEC_DOUBLEW_CFG5                   ((0x15e0  << 2) + 0xfe320000)
// doublew_cfg6: reserved
#define HCODEC_MDEC_DOUBLEW_CFG6                   ((0x15e1  << 2) + 0xfe320000)
// doublew_cfg7: reserved
#define HCODEC_MDEC_DOUBLEW_CFG7                   ((0x15e2  << 2) + 0xfe320000)
// doublew_status[11:0];//[11:0] wrrsp_count_doublew
// doublew_status[12];  //       doublew_status_busy
// doublew_status[13];  //       doublew_status_error
#define HCODEC_MDEC_DOUBLEW_STATUS                 ((0x15e3  << 2) + 0xfe320000)
#define HCODEC_MDEC_EXTIF_CFG0                     ((0x15e4  << 2) + 0xfe320000)
#define HCODEC_MDEC_EXTIF_CFG1                     ((0x15e5  << 2) + 0xfe320000)
#define HCODEC_MDEC_EXTIF_CFG2                     ((0x15e6  << 2) + 0xfe320000)
#define HCODEC_MDEC_EXTIF_STS0                     ((0x15e7  << 2) + 0xfe320000)
#define HCODEC_MDEC_PICW_BUFDW_CFG0                ((0x15e8  << 2) + 0xfe320000)
#define HCODEC_MDEC_PICW_BUFDW_CFG1                ((0x15e9  << 2) + 0xfe320000)
#define HCODEC_MDEC_CAV_LUT_DATAL                  ((0x15ea  << 2) + 0xfe320000)
#define HCODEC_MDEC_CAV_LUT_DATAH                  ((0x15eb  << 2) + 0xfe320000)
#define HCODEC_MDEC_CAV_LUT_ADDR                   ((0x15ec  << 2) + 0xfe320000)
#define HCODEC_MDEC_CAV_CFG0                       ((0x15ed  << 2) + 0xfe320000)
#define HCODEC_MDEC_CRCW                           ((0x15ee  << 2) + 0xfe320000)
#define HCODEC_MDEC_PIC_DC_CTRL2                   ((0x15ef  << 2) + 0xfe320000)
#define HCODEC_IS_NEW_PIC                          ((0x15f0  << 2) + 0xfe320000)
#define HCODEC_AXI_ADDR_34                         ((0x15f1  << 2) + 0xfe320000)
//======================================
//  MC Control Register Bits
//
//======================================
// For bits, just copy the defines...don't translate to addresses
    //`define MC_RESET	    16'h0002
//======================================
//  MB Info Register Bits
//
//======================================
//======================================
//  MB Info Register Bits
//
//======================================
//========================================================================
// DBLK Register:  12'h950 - 12'h97f
//========================================================================
#define HCODEC_DBLK_RST                            ((0x1550  << 2) + 0xfe320000)
#define HCODEC_DBLK_CTRL                           ((0x1551  << 2) + 0xfe320000)
#define HCODEC_DBLK_MB_WID_HEIGHT                  ((0x1552  << 2) + 0xfe320000)
#define HCODEC_DBLK_STATUS                         ((0x1553  << 2) + 0xfe320000)
#define HCODEC_DBLK_CMD_CTRL                       ((0x1554  << 2) + 0xfe320000)
#define HCODEC_DBLK_MB_XY                          ((0x1555  << 2) + 0xfe320000)
#define HCODEC_DBLK_QP                             ((0x1556  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_BHFILT                       ((0x1557  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_BHFILT_HIGH                  ((0x1558  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_BVFILT                       ((0x1559  << 2) + 0xfe320000)
#define HCODEC_DBLK_CB_BFILT                       ((0x155a  << 2) + 0xfe320000)
#define HCODEC_DBLK_CR_BFILT                       ((0x155b  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_HFILT                        ((0x155c  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_HFILT_HIGH                   ((0x155d  << 2) + 0xfe320000)
#define HCODEC_DBLK_Y_VFILT                        ((0x155e  << 2) + 0xfe320000)
#define HCODEC_DBLK_CB_FILT                        ((0x155f  << 2) + 0xfe320000)
#define HCODEC_DBLK_CR_FILT                        ((0x1560  << 2) + 0xfe320000)
#define HCODEC_DBLK_BETAX_QP_SEL                   ((0x1561  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL0                     ((0x1562  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL1                     ((0x1563  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL2                     ((0x1564  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL3                     ((0x1565  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL4                     ((0x1566  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL5                     ((0x1567  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL6                     ((0x1568  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL7                     ((0x1569  << 2) + 0xfe320000)
#define HCODEC_DBLK_CLIP_CTRL8                     ((0x156a  << 2) + 0xfe320000)
#define HCODEC_DBLK_STATUS1                        ((0x156b  << 2) + 0xfe320000)
#define HCODEC_DBLK_GCLK_FREE                      ((0x156c  << 2) + 0xfe320000)
#define HCODEC_DBLK_GCLK_OFF                       ((0x156d  << 2) + 0xfe320000)
#define HCODEC_DBLK_AVSFLAGS                       ((0x156e  << 2) + 0xfe320000)
#define HCODEC_DBLK_ERR_HANDLE                     ((0x156f  << 2) + 0xfe320000)
// bit 09:00  -- start mbx
// bit 25:16  -- start mby
// bit 31     -- mb_start
// bit 15:0
#define HCODEC_DBLK_CBPY                           ((0x1570  << 2) + 0xfe320000)
// bit 11:8 -- deblk_cbpy_bottom
// bit 7:4 -- deblk_cbpy_left
// bit 3:0 -- deblk_cbpy_top
#define HCODEC_DBLK_CBPY_ADJ                       ((0x1571  << 2) + 0xfe320000)
// bit 7:0 -- deblk_cbpc
#define HCODEC_DBLK_CBPC                           ((0x1572  << 2) + 0xfe320000)
// bit 15 -- bottom_mb
// bit 14 -- left_mb
// bit 13 -- top_mb
// bit 12 -- reserved
// bit 11:8 -- deblk_cbpc_bottom
// bit 7:4 -- deblk_cbpc_left
// bit 3:0 -- deblk_cbpc_top
#define HCODEC_DBLK_CBPC_ADJ                       ((0x1573  << 2) + 0xfe320000)
// bit 15:8 -- deblk_hmvd   -- {left_1, left_0, below_1, below_0, block3-0}
// bit 7:0 -- deblk_vmvd    -- {top_1, top_0, below_1, below_0, block3-0}
#define HCODEC_DBLK_VHMVD                          ((0x1574  << 2) + 0xfe320000)
// bit 13:12 -- right_vmvd
// bit 11 -- right_above_vmvd
// bit 10 -- left_below_hmvd
// bit 9 -- disable_dblk_luma
// bit 8 -- disable_dblk_chroma
// bit 7 -- bBelowRefDiff
// bit 6 -- bLeftRefDiff
// bit 5 -- bAboveRefDiff
// bit 4 -- reserved
// bit 3 -- s_below
// bit 2 -- s_left
// bit 1 -- s_above
// bit 0 -- s
#define HCODEC_DBLK_STRONG                         ((0x1575  << 2) + 0xfe320000)
// bit 14:10 -- PQUANT
// bit 9:5 -- left_PQUANT
// bit 4:0 -- top_PQUANT
#define HCODEC_DBLK_RV8_QUANT                      ((0x1576  << 2) + 0xfe320000)
#define HCODEC_DBLK_CBUS_HCMD2                     ((0x1577  << 2) + 0xfe320000)
#define HCODEC_DBLK_CBUS_HCMD1                     ((0x1578  << 2) + 0xfe320000)
#define HCODEC_DBLK_CBUS_HCMD0                     ((0x1579  << 2) + 0xfe320000)
#define HCODEC_DBLK_VLD_HCMD2                      ((0x157a  << 2) + 0xfe320000)
#define HCODEC_DBLK_VLD_HCMD1                      ((0x157b  << 2) + 0xfe320000)
#define HCODEC_DBLK_VLD_HCMD0                      ((0x157c  << 2) + 0xfe320000)
#define HCODEC_DBLK_OST_YBASE                      ((0x157d  << 2) + 0xfe320000)
#define HCODEC_DBLK_OST_CBCRDIFF                   ((0x157e  << 2) + 0xfe320000)
//13:8 dblk thread ID and token
//5:0  dblk prearbiter burst num
#define HCODEC_DBLK_CTRL1                          ((0x157f  << 2) + 0xfe320000)
// MCRCC_CTL1
// 31:3  <reserved[23:0]>
// 2     <cfg_field_pic>
// 1     <sw_rst>
// 0     <bypass_en>
#define HCODEC_MCRCC_CTL1                          ((0x1580  << 2) + 0xfe320000)
// MCRCC_CTL2
// 31:24    <cfg_cache_anc01_c[7:0]>
// 23:16    <cfg_cache_anc01_y[7:0]>
// 15:8     <cfg_cache_anc00_c[7:0]>
// 7:0      <cfg_cache_anc00_y[7:0]>
#define HCODEC_MCRCC_CTL2                          ((0x1581  << 2) + 0xfe320000)
// MCRCC_CTL3
// 31:24    <cfg_cache_anc11_c[7:0]>
// 23:16    <cfg_cache_anc11_y[7:0]>
// 15:8     <cfg_cache_anc10_c[7:0]>
// 7:0      <cfg_cache_anc10_y[7:0]>
#define HCODEC_MCRCC_CTL3                          ((0x1582  << 2) + 0xfe320000)
// bit[31:10] reserved
// bit[9:0] sw_clock_gating control
// [9] vdec clk_en for assist and cbus.
// [8] vdec clk_en for ddr
// [7] vdec clk_en for vcpu
// [6] vdec clk_en for assist
// [5] vdec clk_en for dblk
// [4] vdec clk_en for iqidct
// [3] vdec clk_en for mc
// [2] vdec clk_en for pic_dc
// [1] vdec clk_en for psc
// [0] vdec clk_en for vld
#define HCODEC_GCLK_EN                             ((0x1583  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  Reset assist, mdec's CBUS
// [3]  Reset mdec's VLD
// [4]  Reset mdec's VLD
// [5]  Reset mdec's VLD
// [6]  Reset mdec's IQIDCT
// [7]  Reset mdec's MC
// [8]  Reset mdec's DBLK
// [9]  Reset mdec's PIC_DC
// [10] Reset mdec's Pscale
// [11] Reset vcpu's MCPU
// [12] Reset vcpu's CCPU
// [13] Reset mmc_pre_arb
#define HCODEC_MDEC_SW_RESET                       ((0x1584  << 2) + 0xfe320000)
// [0]      dblkmerge_bypass
// [2:1]    picture_structure
// [3]      is_mbaff_frame
// [5:4]    canvas_write_mode
// [6]      Reserved
// [7]      write_mask_redge
// [31:6]   Reserved
#define HCODEC_MDEC_DBLKWMERGE_CTRL0               ((0x1585  << 2) + 0xfe320000)
// [12:0]   dblkwmerge_pic_w
// [15:13]  Reserved
// [28:16]  dblkwmerge_pic_h
// [31:29]  Reserved
#define HCODEC_MDEC_DBLKWMERGE_CTRL1               ((0x1586  << 2) + 0xfe320000)
//DBLK last address 12'h97f
//
// Closing file:  mdec_regs.h
//
//
// Reading file:  mdec_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_MDEC_CBUS_BASE = 0x15
// -----------------------------------------------
#define VDEC2_MC_CTRL_REG                          ((0x1500  << 2) + 0xfe320000)
#define VDEC2_MC_MB_INFO                           ((0x1501  << 2) + 0xfe320000)
#define VDEC2_MC_PIC_INFO                          ((0x1502  << 2) + 0xfe320000)
#define VDEC2_MC_HALF_PEL_ONE                      ((0x1503  << 2) + 0xfe320000)
#define VDEC2_MC_HALF_PEL_TWO                      ((0x1504  << 2) + 0xfe320000)
#define VDEC2_POWER_CTL_MC                         ((0x1505  << 2) + 0xfe320000)
#define VDEC2_MC_CMD                               ((0x1506  << 2) + 0xfe320000)
#define VDEC2_MC_CTRL0                             ((0x1507  << 2) + 0xfe320000)
#define VDEC2_MC_PIC_W_H                           ((0x1508  << 2) + 0xfe320000)
#define VDEC2_MC_STATUS0                           ((0x1509  << 2) + 0xfe320000)
#define VDEC2_MC_STATUS1                           ((0x150a  << 2) + 0xfe320000)
#define VDEC2_MC_CTRL1                             ((0x150b  << 2) + 0xfe320000)
#define VDEC2_MC_MIX_RATIO0                        ((0x150c  << 2) + 0xfe320000)
#define VDEC2_MC_MIX_RATIO1                        ((0x150d  << 2) + 0xfe320000)
#define VDEC2_MC_DP_MB_XY                          ((0x150e  << 2) + 0xfe320000)
#define VDEC2_MC_OM_MB_XY                          ((0x150f  << 2) + 0xfe320000)
#define VDEC2_PSCALE_RST                           ((0x1510  << 2) + 0xfe320000)
#define VDEC2_PSCALE_CTRL                          ((0x1511  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICI_W                        ((0x1512  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICI_H                        ((0x1513  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICO_W                        ((0x1514  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICO_H                        ((0x1515  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICO_START_X                  ((0x1516  << 2) + 0xfe320000)
#define VDEC2_PSCALE_PICO_START_Y                  ((0x1517  << 2) + 0xfe320000)
#define VDEC2_PSCALE_DUMMY                         ((0x1518  << 2) + 0xfe320000)
#define VDEC2_PSCALE_FILT0_COEF0                   ((0x1519  << 2) + 0xfe320000)
#define VDEC2_PSCALE_FILT0_COEF1                   ((0x151a  << 2) + 0xfe320000)
#define VDEC2_PSCALE_CMD_CTRL                      ((0x151b  << 2) + 0xfe320000)
#define VDEC2_PSCALE_CMD_BLK_X                     ((0x151c  << 2) + 0xfe320000)
#define VDEC2_PSCALE_CMD_BLK_Y                     ((0x151d  << 2) + 0xfe320000)
#define VDEC2_PSCALE_STATUS                        ((0x151e  << 2) + 0xfe320000)
#define VDEC2_PSCALE_BMEM_ADDR                     ((0x151f  << 2) + 0xfe320000)
#define VDEC2_PSCALE_BMEM_DAT                      ((0x1520  << 2) + 0xfe320000)
#define VDEC2_PSCALE_DRAM_BUF_CTRL                 ((0x1521  << 2) + 0xfe320000)
#define VDEC2_PSCALE_MCMD_CTRL                     ((0x1522  << 2) + 0xfe320000)
#define VDEC2_PSCALE_MCMD_XSIZE                    ((0x1523  << 2) + 0xfe320000)
#define VDEC2_PSCALE_MCMD_YSIZE                    ((0x1524  << 2) + 0xfe320000)
#define VDEC2_PSCALE_RBUF_START_BLKX               ((0x1525  << 2) + 0xfe320000)
#define VDEC2_PSCALE_RBUF_START_BLKY               ((0x1526  << 2) + 0xfe320000)
//`define PSCALE_RBUF_MB_WIDTH   8'h27
#define VDEC2_PSCALE_PICO_SHIFT_XY                 ((0x1528  << 2) + 0xfe320000)
#define VDEC2_PSCALE_CTRL1                         ((0x1529  << 2) + 0xfe320000)
//Bit 15, wmask enable
//Bit 14:13, filt0 srckey_less,
//Bit 12:11, filt1 srckey_less, in the case of the interpolated data is equal distance to
//key data and normal data, 00: select normal data, 01: select right data, 10: select key data
//Bit 10:9, srckey mode, 00: equal, 01: less than or equal, 10: great than or equal
//Bit 8, src key enable
//Bit 7:0, y src key
#define VDEC2_PSCALE_SRCKEY_CTRL0                  ((0x152a  << 2) + 0xfe320000)
//Bit 15:8, cb src key
//Bit 7:0, cr src key
#define VDEC2_PSCALE_SRCKEY_CTRL1                  ((0x152b  << 2) + 0xfe320000)
//Bit 22:16 canvas_rd_addr2
//Bit 14:8 canvas_rd_addr1
//Bit 6:0 canvas_rd_addr1
#define VDEC2_PSCALE_CANVAS_RD_ADDR                ((0x152c  << 2) + 0xfe320000)
//Bit 22:16 canvas_wr_addr2
//Bit 14:8 canvas_wr_addr1
//Bit 6:0 canvas_wr_addr1
#define VDEC2_PSCALE_CANVAS_WR_ADDR                ((0x152d  << 2) + 0xfe320000)
//bit 13:8 pscale thread ID and token
//bit 7 disable write response count adding to busy bit
//bit 5:0  pscale prearbiter burst num
#define VDEC2_PSCALE_CTRL2                         ((0x152e  << 2) + 0xfe320000)
//   31 - use_omem_mb_xy_auto
//23:16 - omem_max_mb_x
//15:8  - omem_mb_y_auto
// 7:0  - omem_mb_x_auto
#define VDEC2_HDEC_MC_OMEM_AUTO                    ((0x1530  << 2) + 0xfe320000)
#define VDEC2_HDEC_MC_MBRIGHT_IDX                  ((0x1531  << 2) + 0xfe320000)
#define VDEC2_HDEC_MC_MBRIGHT_RD                   ((0x1532  << 2) + 0xfe320000)
// crc check
#define VDEC2_VDEC_MC_CRC_CTL                      ((0x1533  << 2) + 0xfe320000)
#define VDEC2_VDEC_MC_CRC_SEED                     ((0x1534  << 2) + 0xfe320000)
#define VDEC2_VDEC_MC_CRC                          ((0x1535  << 2) + 0xfe320000)
#define VDEC2_VDEC_DBLK_CRC_CTL                    ((0x1536  << 2) + 0xfe320000)
#define VDEC2_VDEC_DBLK_CRC_SEED                   ((0x1537  << 2) + 0xfe320000)
#define VDEC2_VDEC_DBLK_CRC                        ((0x1538  << 2) + 0xfe320000)
#define VDEC2_VDEC_PICDC_EXTIF_CRC_CTL             ((0x1539  << 2) + 0xfe320000)
#define VDEC2_VDEC_PICDC_EXTIF_CRC_SEED            ((0x153a  << 2) + 0xfe320000)
#define VDEC2_VDEC_PICDC_EXTIF_CRC                 ((0x153b  << 2) + 0xfe320000)
#define VDEC2_VDEC_PSC_IQITCAV_CRC_CTL             ((0x153c  << 2) + 0xfe320000)
#define VDEC2_VDEC_PSC_IQITCAV_CRC_SEED            ((0x153d  << 2) + 0xfe320000)
#define VDEC2_VDEC_PSC_IQITCAV_CRC                 ((0x153e  << 2) + 0xfe320000)
#define VDEC2_MC_MPORT_CTRL                        ((0x1540  << 2) + 0xfe320000)
#define VDEC2_MC_MPORT_DAT                         ((0x1541  << 2) + 0xfe320000)
#define VDEC2_MC_WT_PRED_CTRL                      ((0x1542  << 2) + 0xfe320000)
#define VDEC2_MC_MBBOT_ST_EVEN_ADDR                ((0x1544  << 2) + 0xfe320000)
#define VDEC2_MC_MBBOT_ST_ODD_ADDR                 ((0x1545  << 2) + 0xfe320000)
#define VDEC2_MC_DPDN_MB_XY                        ((0x1546  << 2) + 0xfe320000)
#define VDEC2_MC_OMDN_MB_XY                        ((0x1547  << 2) + 0xfe320000)
#define VDEC2_MC_HCMDBUF_H                         ((0x1548  << 2) + 0xfe320000)
#define VDEC2_MC_HCMDBUF_L                         ((0x1549  << 2) + 0xfe320000)
#define VDEC2_MC_HCMD_H                            ((0x154a  << 2) + 0xfe320000)
#define VDEC2_MC_HCMD_L                            ((0x154b  << 2) + 0xfe320000)
#define VDEC2_MC_IDCT_DAT                          ((0x154c  << 2) + 0xfe320000)
#define VDEC2_MC_CTRL_GCLK_CTRL                    ((0x154d  << 2) + 0xfe320000)
#define VDEC2_MC_OTHER_GCLK_CTRL                   ((0x154e  << 2) + 0xfe320000)
//Bit 29:24, mbbot thread ID and token
//Bit 21:16, mc read/write thread ID and token
//Bit 13:8,  mbbot pre-arbiter burst number
//Bit 5:0,   mc pre-arbiter burst number
#define VDEC2_MC_CTRL2                             ((0x154f  << 2) + 0xfe320000)
// `define DBLK_QUANT            8'h76 // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define ANC1_CANVAS_ADDR      8'h80
//`define ANC2_CANVAS_ADDR      8'h81
//`define REC_CANVAS_ADDR       8'h89
//`define MDEC_PIC_W          8'h8c
//`define MDEC_PIC_H          8'h8d
// mdec_pic_dc_mux_ctrl[31]  -- mcr_hevc_mode
#define VDEC2_MDEC_PIC_DC_MUX_CTRL                 ((0x158d  << 2) + 0xfe320000)
#define VDEC2_MDEC_PIC_DC_CTRL                     ((0x158e  << 2) + 0xfe320000)
#define VDEC2_MDEC_PIC_DC_STATUS                   ((0x158f  << 2) + 0xfe320000)
#define VDEC2_ANC0_CANVAS_ADDR                     ((0x1590  << 2) + 0xfe320000)
#define VDEC2_ANC1_CANVAS_ADDR                     ((0x1591  << 2) + 0xfe320000)
#define VDEC2_ANC2_CANVAS_ADDR                     ((0x1592  << 2) + 0xfe320000)
#define VDEC2_ANC3_CANVAS_ADDR                     ((0x1593  << 2) + 0xfe320000)
#define VDEC2_ANC4_CANVAS_ADDR                     ((0x1594  << 2) + 0xfe320000)
#define VDEC2_ANC5_CANVAS_ADDR                     ((0x1595  << 2) + 0xfe320000)
#define VDEC2_ANC6_CANVAS_ADDR                     ((0x1596  << 2) + 0xfe320000)
#define VDEC2_ANC7_CANVAS_ADDR                     ((0x1597  << 2) + 0xfe320000)
#define VDEC2_ANC8_CANVAS_ADDR                     ((0x1598  << 2) + 0xfe320000)
#define VDEC2_ANC9_CANVAS_ADDR                     ((0x1599  << 2) + 0xfe320000)
#define VDEC2_ANC10_CANVAS_ADDR                    ((0x159a  << 2) + 0xfe320000)
#define VDEC2_ANC11_CANVAS_ADDR                    ((0x159b  << 2) + 0xfe320000)
#define VDEC2_ANC12_CANVAS_ADDR                    ((0x159c  << 2) + 0xfe320000)
#define VDEC2_ANC13_CANVAS_ADDR                    ((0x159d  << 2) + 0xfe320000)
#define VDEC2_ANC14_CANVAS_ADDR                    ((0x159e  << 2) + 0xfe320000)
#define VDEC2_ANC15_CANVAS_ADDR                    ((0x159f  << 2) + 0xfe320000)
#define VDEC2_ANC16_CANVAS_ADDR                    ((0x15a0  << 2) + 0xfe320000)
#define VDEC2_ANC17_CANVAS_ADDR                    ((0x15a1  << 2) + 0xfe320000)
#define VDEC2_ANC18_CANVAS_ADDR                    ((0x15a2  << 2) + 0xfe320000)
#define VDEC2_ANC19_CANVAS_ADDR                    ((0x15a3  << 2) + 0xfe320000)
#define VDEC2_ANC20_CANVAS_ADDR                    ((0x15a4  << 2) + 0xfe320000)
#define VDEC2_ANC21_CANVAS_ADDR                    ((0x15a5  << 2) + 0xfe320000)
#define VDEC2_ANC22_CANVAS_ADDR                    ((0x15a6  << 2) + 0xfe320000)
#define VDEC2_ANC23_CANVAS_ADDR                    ((0x15a7  << 2) + 0xfe320000)
#define VDEC2_ANC24_CANVAS_ADDR                    ((0x15a8  << 2) + 0xfe320000)
#define VDEC2_ANC25_CANVAS_ADDR                    ((0x15a9  << 2) + 0xfe320000)
#define VDEC2_ANC26_CANVAS_ADDR                    ((0x15aa  << 2) + 0xfe320000)
#define VDEC2_ANC27_CANVAS_ADDR                    ((0x15ab  << 2) + 0xfe320000)
#define VDEC2_ANC28_CANVAS_ADDR                    ((0x15ac  << 2) + 0xfe320000)
#define VDEC2_ANC29_CANVAS_ADDR                    ((0x15ad  << 2) + 0xfe320000)
#define VDEC2_ANC30_CANVAS_ADDR                    ((0x15ae  << 2) + 0xfe320000)
#define VDEC2_ANC31_CANVAS_ADDR                    ((0x15af  << 2) + 0xfe320000)
#define VDEC2_DBKR_CANVAS_ADDR                     ((0x15b0  << 2) + 0xfe320000)
#define VDEC2_DBKW_CANVAS_ADDR                     ((0x15b1  << 2) + 0xfe320000)
#define VDEC2_REC_CANVAS_ADDR                      ((0x15b2  << 2) + 0xfe320000)
//28:24, read/write, current canvas idx, used in h264 only now
//23:0, read only, current canvas address, 23:16, Cr canvas addr, 15:8, Cb canvas addr, 7:0, Y  canvas addr
#define VDEC2_CURR_CANVAS_CTRL                     ((0x15b3  << 2) + 0xfe320000)
#define VDEC2_MDEC_PIC_DC_THRESH                   ((0x15b8  << 2) + 0xfe320000)
#define VDEC2_MDEC_PICR_BUF_STATUS                 ((0x15b9  << 2) + 0xfe320000)
#define VDEC2_MDEC_PICW_BUF_STATUS                 ((0x15ba  << 2) + 0xfe320000)
#define VDEC2_MCW_DBLK_WRRSP_CNT                   ((0x15bb  << 2) + 0xfe320000)
#define VDEC2_MC_MBBOT_WRRSP_CNT                   ((0x15bc  << 2) + 0xfe320000)
#define VDEC2_MDEC_PICW_BUF2_STATUS                ((0x15bd  << 2) + 0xfe320000)
#define VDEC2_WRRSP_FIFO_PICW_DBK                  ((0x15be  << 2) + 0xfe320000)
#define VDEC2_WRRSP_FIFO_PICW_MC                   ((0x15bf  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_0                         ((0x15c0  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_1                         ((0x15c1  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_2                         ((0x15c2  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_3                         ((0x15c3  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_4                         ((0x15c4  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_5                         ((0x15c5  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_6                         ((0x15c6  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_7                         ((0x15c7  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_8                         ((0x15c8  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_9                         ((0x15c9  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_A                         ((0x15ca  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_B                         ((0x15cb  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_C                         ((0x15cc  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_D                         ((0x15cd  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_E                         ((0x15ce  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_F                         ((0x15cf  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_G                         ((0x15d0  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_H                         ((0x15d1  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_I                         ((0x15d2  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_J                         ((0x15d3  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_K                         ((0x15d4  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_L                         ((0x15d5  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_M                         ((0x15d6  << 2) + 0xfe320000)
#define VDEC2_AV_SCRATCH_N                         ((0x15d7  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_co_mb
// bit[21:16] A_id_co_mb
// bit[11:0] wrrsp_count_co_mb
#define VDEC2_WRRSP_CO_MB                          ((0x15d8  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_dcac
// bit[21:16] A_id_dcac
// bit[11:0] wrrsp_count_dcac
#define VDEC2_WRRSP_DCAC                           ((0x15d9  << 2) + 0xfe320000)
// bit[11:0] wrrsp_count_vld
#define VDEC2_WRRSP_VLD                            ((0x15da  << 2) + 0xfe320000)
// doublew_cfg0[0];     //       Second Channel Enable, 1:Enable 0:Disable
// doublew_cfg0[3:1];   // [2:0] Endian Control for Luma
// doublew_cfg0[5:4];   // [1:0] Pixel sel by horizontal, 0x:1/2 10:left 11:right
// doublew_cfg0[7:6];   // [1:0] Pixel sel by vertical,   0x:1/2 10:up 11:down
// doublew_cfg0[8];     //       Size by horizontal, 0:original size 1: 1/2 shrunken size
// doublew_cfg0[9];     //       Size by vertical,   0:original size 1: 1/2 shrunken size
// doublew_cfg0[10];    //       1:Round 0:Truncation
// doublew_cfg0[11];    //       DMA Urgent
// doublew_cfg0[17:12]; // [5:0] DMA Burst Number
// doublew_cfg0[23:18]; // [5:0] DMA ID
// doublew_cfg0[26:24]; // [2:0] Endian Control for Chroma
// doublew_cfg0[27];    //       Source from, 1:MCW 0:DBLK
// doublew_cfg0[29:28]; // [1:0] 0x:select both top and bottom 10:select top 11:select bottom
// doublew_cfg0[30];    //       0:no merge 1:automatic merge
// doublew_cfg0[31];    //       0:Y addr no change 1:Y addr divided to half
#define VDEC2_MDEC_DOUBLEW_CFG0                    ((0x15db  << 2) + 0xfe320000)
// doublew_cfg1[7:0];   // [7:0] DMA Canvas Address for Luma
// doublew_cfg1[15:8];  // [7:0] DMA Canvas Address for Chroma
// doublew_cfg1[16];    //       Disable 1st Write -
// doublew_cfg1[17];    //       Reverse to original version -
// doublew_cfg1[18];    //       DMA Address Mode - 0:Canvas Mode 1:Non-Canvas Mode
#define VDEC2_MDEC_DOUBLEW_CFG1                    ((0x15dc  << 2) + 0xfe320000)
// doublew_cfg2[11:0];  //[11:0] vertical flip initial value
// doublew_cfg2[15];    //       vertical flip enable
// doublew_cfg2[24:16]; // [8:0] horizontal flip initial value
// doublew_cfg2[31];    //       horizontal flip enable
#define VDEC2_MDEC_DOUBLEW_CFG2                    ((0x15dd  << 2) + 0xfe320000)
// doublew_cfg3[31:0];  //[31:0] non-canvas start address for Luma -
#define VDEC2_MDEC_DOUBLEW_CFG3                    ((0x15de  << 2) + 0xfe320000)
// doublew_cfg4[31:0];  //[31:0] non-canvas start address for Chroma -
#define VDEC2_MDEC_DOUBLEW_CFG4                    ((0x15df  << 2) + 0xfe320000)
// doublew_cfg5[12:0];  //[12:0] non-canvas picture width for Luma -
// doublew_cfg5[28:16]; //[12:0] non-canvas picture width for Chroma -
#define VDEC2_MDEC_DOUBLEW_CFG5                    ((0x15e0  << 2) + 0xfe320000)
// doublew_cfg6: reserved
#define VDEC2_MDEC_DOUBLEW_CFG6                    ((0x15e1  << 2) + 0xfe320000)
// doublew_cfg7: reserved
#define VDEC2_MDEC_DOUBLEW_CFG7                    ((0x15e2  << 2) + 0xfe320000)
// doublew_status[11:0];//[11:0] wrrsp_count_doublew
// doublew_status[12];  //       doublew_status_busy
// doublew_status[13];  //       doublew_status_error
#define VDEC2_MDEC_DOUBLEW_STATUS                  ((0x15e3  << 2) + 0xfe320000)
#define VDEC2_MDEC_EXTIF_CFG0                      ((0x15e4  << 2) + 0xfe320000)
#define VDEC2_MDEC_EXTIF_CFG1                      ((0x15e5  << 2) + 0xfe320000)
#define VDEC2_MDEC_EXTIF_CFG2                      ((0x15e6  << 2) + 0xfe320000)
#define VDEC2_MDEC_EXTIF_STS0                      ((0x15e7  << 2) + 0xfe320000)
#define VDEC2_MDEC_PICW_BUFDW_CFG0                 ((0x15e8  << 2) + 0xfe320000)
#define VDEC2_MDEC_PICW_BUFDW_CFG1                 ((0x15e9  << 2) + 0xfe320000)
#define VDEC2_MDEC_CAV_LUT_DATAL                   ((0x15ea  << 2) + 0xfe320000)
#define VDEC2_MDEC_CAV_LUT_DATAH                   ((0x15eb  << 2) + 0xfe320000)
#define VDEC2_MDEC_CAV_LUT_ADDR                    ((0x15ec  << 2) + 0xfe320000)
#define VDEC2_MDEC_CAV_CFG0                        ((0x15ed  << 2) + 0xfe320000)
#define VDEC2_MDEC_CRCW                            ((0x15ee  << 2) + 0xfe320000)
#define VDEC2_MDEC_PIC_DC_CTRL2                    ((0x15ef  << 2) + 0xfe320000)
#define VDEC2_IS_NEW_PIC                           ((0x15f0  << 2) + 0xfe320000)
#define VDEC2_AXI_ADDR_34                          ((0x15f1  << 2) + 0xfe320000)
//======================================
//  MC Control Register Bits
//
//======================================
// For bits, just copy the defines...don't translate to addresses
    //`define MC_RESET	    16'h0002
//======================================
//  MB Info Register Bits
//
//======================================
//======================================
//  MB Info Register Bits
//
//======================================
//========================================================================
// DBLK Register:  12'h950 - 12'h97f
//========================================================================
#define VDEC2_DBLK_RST                             ((0x1550  << 2) + 0xfe320000)
#define VDEC2_DBLK_CTRL                            ((0x1551  << 2) + 0xfe320000)
#define VDEC2_DBLK_MB_WID_HEIGHT                   ((0x1552  << 2) + 0xfe320000)
#define VDEC2_DBLK_STATUS                          ((0x1553  << 2) + 0xfe320000)
#define VDEC2_DBLK_CMD_CTRL                        ((0x1554  << 2) + 0xfe320000)
#define VDEC2_DBLK_MB_XY                           ((0x1555  << 2) + 0xfe320000)
#define VDEC2_DBLK_QP                              ((0x1556  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_BHFILT                        ((0x1557  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_BHFILT_HIGH                   ((0x1558  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_BVFILT                        ((0x1559  << 2) + 0xfe320000)
#define VDEC2_DBLK_CB_BFILT                        ((0x155a  << 2) + 0xfe320000)
#define VDEC2_DBLK_CR_BFILT                        ((0x155b  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_HFILT                         ((0x155c  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_HFILT_HIGH                    ((0x155d  << 2) + 0xfe320000)
#define VDEC2_DBLK_Y_VFILT                         ((0x155e  << 2) + 0xfe320000)
#define VDEC2_DBLK_CB_FILT                         ((0x155f  << 2) + 0xfe320000)
#define VDEC2_DBLK_CR_FILT                         ((0x1560  << 2) + 0xfe320000)
#define VDEC2_DBLK_BETAX_QP_SEL                    ((0x1561  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL0                      ((0x1562  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL1                      ((0x1563  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL2                      ((0x1564  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL3                      ((0x1565  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL4                      ((0x1566  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL5                      ((0x1567  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL6                      ((0x1568  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL7                      ((0x1569  << 2) + 0xfe320000)
#define VDEC2_DBLK_CLIP_CTRL8                      ((0x156a  << 2) + 0xfe320000)
#define VDEC2_DBLK_STATUS1                         ((0x156b  << 2) + 0xfe320000)
#define VDEC2_DBLK_GCLK_FREE                       ((0x156c  << 2) + 0xfe320000)
#define VDEC2_DBLK_GCLK_OFF                        ((0x156d  << 2) + 0xfe320000)
#define VDEC2_DBLK_AVSFLAGS                        ((0x156e  << 2) + 0xfe320000)
#define VDEC2_DBLK_ERR_HANDLE                      ((0x156f  << 2) + 0xfe320000)
// bit 09:00  -- start mbx
// bit 25:16  -- start mby
// bit 31     -- mb_start
// bit 15:0
#define VDEC2_DBLK_CBPY                            ((0x1570  << 2) + 0xfe320000)
// bit 11:8 -- deblk_cbpy_bottom
// bit 7:4 -- deblk_cbpy_left
// bit 3:0 -- deblk_cbpy_top
#define VDEC2_DBLK_CBPY_ADJ                        ((0x1571  << 2) + 0xfe320000)
// bit 7:0 -- deblk_cbpc
#define VDEC2_DBLK_CBPC                            ((0x1572  << 2) + 0xfe320000)
// bit 15 -- bottom_mb
// bit 14 -- left_mb
// bit 13 -- top_mb
// bit 12 -- reserved
// bit 11:8 -- deblk_cbpc_bottom
// bit 7:4 -- deblk_cbpc_left
// bit 3:0 -- deblk_cbpc_top
#define VDEC2_DBLK_CBPC_ADJ                        ((0x1573  << 2) + 0xfe320000)
// bit 15:8 -- deblk_hmvd   -- {left_1, left_0, below_1, below_0, block3-0}
// bit 7:0 -- deblk_vmvd    -- {top_1, top_0, below_1, below_0, block3-0}
#define VDEC2_DBLK_VHMVD                           ((0x1574  << 2) + 0xfe320000)
// bit 13:12 -- right_vmvd
// bit 11 -- right_above_vmvd
// bit 10 -- left_below_hmvd
// bit 9 -- disable_dblk_luma
// bit 8 -- disable_dblk_chroma
// bit 7 -- bBelowRefDiff
// bit 6 -- bLeftRefDiff
// bit 5 -- bAboveRefDiff
// bit 4 -- reserved
// bit 3 -- s_below
// bit 2 -- s_left
// bit 1 -- s_above
// bit 0 -- s
#define VDEC2_DBLK_STRONG                          ((0x1575  << 2) + 0xfe320000)
// bit 14:10 -- PQUANT
// bit 9:5 -- left_PQUANT
// bit 4:0 -- top_PQUANT
#define VDEC2_DBLK_RV8_QUANT                       ((0x1576  << 2) + 0xfe320000)
#define VDEC2_DBLK_CBUS_HCMD2                      ((0x1577  << 2) + 0xfe320000)
#define VDEC2_DBLK_CBUS_HCMD1                      ((0x1578  << 2) + 0xfe320000)
#define VDEC2_DBLK_CBUS_HCMD0                      ((0x1579  << 2) + 0xfe320000)
#define VDEC2_DBLK_VLD_HCMD2                       ((0x157a  << 2) + 0xfe320000)
#define VDEC2_DBLK_VLD_HCMD1                       ((0x157b  << 2) + 0xfe320000)
#define VDEC2_DBLK_VLD_HCMD0                       ((0x157c  << 2) + 0xfe320000)
#define VDEC2_DBLK_OST_YBASE                       ((0x157d  << 2) + 0xfe320000)
#define VDEC2_DBLK_OST_CBCRDIFF                    ((0x157e  << 2) + 0xfe320000)
//13:8 dblk thread ID and token
//5:0  dblk prearbiter burst num
#define VDEC2_DBLK_CTRL1                           ((0x157f  << 2) + 0xfe320000)
// MCRCC_CTL1
// 31:3  <reserved[23:0]>
// 2     <cfg_field_pic>
// 1     <sw_rst>
// 0     <bypass_en>
#define VDEC2_MCRCC_CTL1                           ((0x1580  << 2) + 0xfe320000)
// MCRCC_CTL2
// 31:24    <cfg_cache_anc01_c[7:0]>
// 23:16    <cfg_cache_anc01_y[7:0]>
// 15:8     <cfg_cache_anc00_c[7:0]>
// 7:0      <cfg_cache_anc00_y[7:0]>
#define VDEC2_MCRCC_CTL2                           ((0x1581  << 2) + 0xfe320000)
// MCRCC_CTL3
// 31:24    <cfg_cache_anc11_c[7:0]>
// 23:16    <cfg_cache_anc11_y[7:0]>
// 15:8     <cfg_cache_anc10_c[7:0]>
// 7:0      <cfg_cache_anc10_y[7:0]>
#define VDEC2_MCRCC_CTL3                           ((0x1582  << 2) + 0xfe320000)
// bit[31:10] reserved
// bit[9:0] sw_clock_gating control
// [9] vdec clk_en for assist and cbus.
// [8] vdec clk_en for ddr
// [7] vdec clk_en for vcpu
// [6] vdec clk_en for assist
// [5] vdec clk_en for dblk
// [4] vdec clk_en for iqidct
// [3] vdec clk_en for mc
// [2] vdec clk_en for pic_dc
// [1] vdec clk_en for psc
// [0] vdec clk_en for vld
#define VDEC2_GCLK_EN                              ((0x1583  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  Reset assist, mdec's CBUS
// [3]  Reset mdec's VLD
// [4]  Reset mdec's VLD
// [5]  Reset mdec's VLD
// [6]  Reset mdec's IQIDCT
// [7]  Reset mdec's MC
// [8]  Reset mdec's DBLK
// [9]  Reset mdec's PIC_DC
// [10] Reset mdec's Pscale
// [11] Reset vcpu's MCPU
// [12] Reset vcpu's CCPU
// [13] Reset mmc_pre_arb
#define VDEC2_MDEC_SW_RESET                        ((0x1584  << 2) + 0xfe320000)
// [0]      dblkmerge_bypass
// [2:1]    picture_structure
// [3]      is_mbaff_frame
// [5:4]    canvas_write_mode
// [6]      Reserved
// [7]      write_mask_redge
// [31:6]   Reserved
#define VDEC2_MDEC_DBLKWMERGE_CTRL0                ((0x1585  << 2) + 0xfe320000)
// [12:0]   dblkwmerge_pic_w
// [15:13]  Reserved
// [28:16]  dblkwmerge_pic_h
// [31:29]  Reserved
#define VDEC2_MDEC_DBLKWMERGE_CTRL1                ((0x1586  << 2) + 0xfe320000)
//DBLK last address 12'h97f
//
// Closing file:  mdec_regs.h
//
//
// Reading file:  mdec_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_MDEC_CBUS_BASE = 0x15
// -----------------------------------------------
#define HEVC_MC_CTRL_REG                           ((0x3500  << 2) + 0xfe320000)
#define HEVC_MC_MB_INFO                            ((0x3501  << 2) + 0xfe320000)
#define HEVC_MC_PIC_INFO                           ((0x3502  << 2) + 0xfe320000)
#define HEVC_MC_HALF_PEL_ONE                       ((0x3503  << 2) + 0xfe320000)
#define HEVC_MC_HALF_PEL_TWO                       ((0x3504  << 2) + 0xfe320000)
#define HEVC_POWER_CTL_MC                          ((0x3505  << 2) + 0xfe320000)
#define HEVC_MC_CMD                                ((0x3506  << 2) + 0xfe320000)
#define HEVC_MC_CTRL0                              ((0x3507  << 2) + 0xfe320000)
#define HEVC_MC_PIC_W_H                            ((0x3508  << 2) + 0xfe320000)
#define HEVC_MC_STATUS0                            ((0x3509  << 2) + 0xfe320000)
#define HEVC_MC_STATUS1                            ((0x350a  << 2) + 0xfe320000)
#define HEVC_MC_CTRL1                              ((0x350b  << 2) + 0xfe320000)
#define HEVC_MC_MIX_RATIO0                         ((0x350c  << 2) + 0xfe320000)
#define HEVC_MC_MIX_RATIO1                         ((0x350d  << 2) + 0xfe320000)
#define HEVC_MC_DP_MB_XY                           ((0x350e  << 2) + 0xfe320000)
#define HEVC_MC_OM_MB_XY                           ((0x350f  << 2) + 0xfe320000)
#define HEVC_PSCALE_RST                            ((0x3510  << 2) + 0xfe320000)
#define HEVC_PSCALE_CTRL                           ((0x3511  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICI_W                         ((0x3512  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICI_H                         ((0x3513  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICO_W                         ((0x3514  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICO_H                         ((0x3515  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICO_START_X                   ((0x3516  << 2) + 0xfe320000)
#define HEVC_PSCALE_PICO_START_Y                   ((0x3517  << 2) + 0xfe320000)
#define HEVC_PSCALE_DUMMY                          ((0x3518  << 2) + 0xfe320000)
#define HEVC_PSCALE_FILT0_COEF0                    ((0x3519  << 2) + 0xfe320000)
#define HEVC_PSCALE_FILT0_COEF1                    ((0x351a  << 2) + 0xfe320000)
#define HEVC_PSCALE_CMD_CTRL                       ((0x351b  << 2) + 0xfe320000)
#define HEVC_PSCALE_CMD_BLK_X                      ((0x351c  << 2) + 0xfe320000)
#define HEVC_PSCALE_CMD_BLK_Y                      ((0x351d  << 2) + 0xfe320000)
#define HEVC_PSCALE_STATUS                         ((0x351e  << 2) + 0xfe320000)
#define HEVC_PSCALE_BMEM_ADDR                      ((0x351f  << 2) + 0xfe320000)
#define HEVC_PSCALE_BMEM_DAT                       ((0x3520  << 2) + 0xfe320000)
#define HEVC_PSCALE_DRAM_BUF_CTRL                  ((0x3521  << 2) + 0xfe320000)
#define HEVC_PSCALE_MCMD_CTRL                      ((0x3522  << 2) + 0xfe320000)
#define HEVC_PSCALE_MCMD_XSIZE                     ((0x3523  << 2) + 0xfe320000)
#define HEVC_PSCALE_MCMD_YSIZE                     ((0x3524  << 2) + 0xfe320000)
#define HEVC_PSCALE_RBUF_START_BLKX                ((0x3525  << 2) + 0xfe320000)
#define HEVC_PSCALE_RBUF_START_BLKY                ((0x3526  << 2) + 0xfe320000)
//`define PSCALE_RBUF_MB_WIDTH   8'h27
#define HEVC_PSCALE_PICO_SHIFT_XY                  ((0x3528  << 2) + 0xfe320000)
#define HEVC_PSCALE_CTRL1                          ((0x3529  << 2) + 0xfe320000)
//Bit 15, wmask enable
//Bit 14:13, filt0 srckey_less,
//Bit 12:11, filt1 srckey_less, in the case of the interpolated data is equal distance to
//key data and normal data, 00: select normal data, 01: select right data, 10: select key data
//Bit 10:9, srckey mode, 00: equal, 01: less than or equal, 10: great than or equal
//Bit 8, src key enable
//Bit 7:0, y src key
#define HEVC_PSCALE_SRCKEY_CTRL0                   ((0x352a  << 2) + 0xfe320000)
//Bit 15:8, cb src key
//Bit 7:0, cr src key
#define HEVC_PSCALE_SRCKEY_CTRL1                   ((0x352b  << 2) + 0xfe320000)
//Bit 22:16 canvas_rd_addr2
//Bit 14:8 canvas_rd_addr1
//Bit 6:0 canvas_rd_addr1
#define HEVC_PSCALE_CANVAS_RD_ADDR                 ((0x352c  << 2) + 0xfe320000)
//Bit 22:16 canvas_wr_addr2
//Bit 14:8 canvas_wr_addr1
//Bit 6:0 canvas_wr_addr1
#define HEVC_PSCALE_CANVAS_WR_ADDR                 ((0x352d  << 2) + 0xfe320000)
//bit 13:8 pscale thread ID and token
//bit 7 disable write response count adding to busy bit
//bit 5:0  pscale prearbiter burst num
#define HEVC_PSCALE_CTRL2                          ((0x352e  << 2) + 0xfe320000)
//   31 - use_omem_mb_xy_auto
//23:16 - omem_max_mb_x
//15:8  - omem_mb_y_auto
// 7:0  - omem_mb_x_auto
#define HEVC_HDEC_MC_OMEM_AUTO                     ((0x3530  << 2) + 0xfe320000)
#define HEVC_HDEC_MC_MBRIGHT_IDX                   ((0x3531  << 2) + 0xfe320000)
#define HEVC_HDEC_MC_MBRIGHT_RD                    ((0x3532  << 2) + 0xfe320000)
// crc check
#define HEVC_VDEC_MC_CRC_CTL                       ((0x3533  << 2) + 0xfe320000)
#define HEVC_VDEC_MC_CRC_SEED                      ((0x3534  << 2) + 0xfe320000)
#define HEVC_VDEC_MC_CRC                           ((0x3535  << 2) + 0xfe320000)
#define HEVC_VDEC_DBLK_CRC_CTL                     ((0x3536  << 2) + 0xfe320000)
#define HEVC_VDEC_DBLK_CRC_SEED                    ((0x3537  << 2) + 0xfe320000)
#define HEVC_VDEC_DBLK_CRC                         ((0x3538  << 2) + 0xfe320000)
#define HEVC_VDEC_PICDC_EXTIF_CRC_CTL              ((0x3539  << 2) + 0xfe320000)
#define HEVC_VDEC_PICDC_EXTIF_CRC_SEED             ((0x353a  << 2) + 0xfe320000)
#define HEVC_VDEC_PICDC_EXTIF_CRC                  ((0x353b  << 2) + 0xfe320000)
#define HEVC_VDEC_PSC_IQITCAV_CRC_CTL              ((0x353c  << 2) + 0xfe320000)
#define HEVC_VDEC_PSC_IQITCAV_CRC_SEED             ((0x353d  << 2) + 0xfe320000)
#define HEVC_VDEC_PSC_IQITCAV_CRC                  ((0x353e  << 2) + 0xfe320000)
#define HEVC_MC_MPORT_CTRL                         ((0x3540  << 2) + 0xfe320000)
#define HEVC_MC_MPORT_DAT                          ((0x3541  << 2) + 0xfe320000)
#define HEVC_MC_WT_PRED_CTRL                       ((0x3542  << 2) + 0xfe320000)
#define HEVC_MC_MBBOT_ST_EVEN_ADDR                 ((0x3544  << 2) + 0xfe320000)
#define HEVC_MC_MBBOT_ST_ODD_ADDR                  ((0x3545  << 2) + 0xfe320000)
#define HEVC_MC_DPDN_MB_XY                         ((0x3546  << 2) + 0xfe320000)
#define HEVC_MC_OMDN_MB_XY                         ((0x3547  << 2) + 0xfe320000)
#define HEVC_MC_HCMDBUF_H                          ((0x3548  << 2) + 0xfe320000)
#define HEVC_MC_HCMDBUF_L                          ((0x3549  << 2) + 0xfe320000)
#define HEVC_MC_HCMD_H                             ((0x354a  << 2) + 0xfe320000)
#define HEVC_MC_HCMD_L                             ((0x354b  << 2) + 0xfe320000)
#define HEVC_MC_IDCT_DAT                           ((0x354c  << 2) + 0xfe320000)
#define HEVC_MC_CTRL_GCLK_CTRL                     ((0x354d  << 2) + 0xfe320000)
#define HEVC_MC_OTHER_GCLK_CTRL                    ((0x354e  << 2) + 0xfe320000)
//Bit 29:24, mbbot thread ID and token
//Bit 21:16, mc read/write thread ID and token
//Bit 13:8,  mbbot pre-arbiter burst number
//Bit 5:0,   mc pre-arbiter burst number
#define HEVC_MC_CTRL2                              ((0x354f  << 2) + 0xfe320000)
// `define DBLK_QUANT            8'h76 // ONLY for $ucode/real/amrisc/rv.s, reg value from apollo
//`define ANC1_CANVAS_ADDR      8'h80
//`define ANC2_CANVAS_ADDR      8'h81
//`define REC_CANVAS_ADDR       8'h89
//`define MDEC_PIC_W          8'h8c
//`define MDEC_PIC_H          8'h8d
// mdec_pic_dc_mux_ctrl[31]  -- mcr_hevc_mode
#define HEVC_MDEC_PIC_DC_MUX_CTRL                  ((0x358d  << 2) + 0xfe320000)
#define HEVC_MDEC_PIC_DC_CTRL                      ((0x358e  << 2) + 0xfe320000)
#define HEVC_MDEC_PIC_DC_STATUS                    ((0x358f  << 2) + 0xfe320000)
#define HEVC_ANC0_CANVAS_ADDR                      ((0x3590  << 2) + 0xfe320000)
#define HEVC_ANC1_CANVAS_ADDR                      ((0x3591  << 2) + 0xfe320000)
#define HEVC_ANC2_CANVAS_ADDR                      ((0x3592  << 2) + 0xfe320000)
#define HEVC_ANC3_CANVAS_ADDR                      ((0x3593  << 2) + 0xfe320000)
#define HEVC_ANC4_CANVAS_ADDR                      ((0x3594  << 2) + 0xfe320000)
#define HEVC_ANC5_CANVAS_ADDR                      ((0x3595  << 2) + 0xfe320000)
#define HEVC_ANC6_CANVAS_ADDR                      ((0x3596  << 2) + 0xfe320000)
#define HEVC_ANC7_CANVAS_ADDR                      ((0x3597  << 2) + 0xfe320000)
#define HEVC_ANC8_CANVAS_ADDR                      ((0x3598  << 2) + 0xfe320000)
#define HEVC_ANC9_CANVAS_ADDR                      ((0x3599  << 2) + 0xfe320000)
#define HEVC_ANC10_CANVAS_ADDR                     ((0x359a  << 2) + 0xfe320000)
#define HEVC_ANC11_CANVAS_ADDR                     ((0x359b  << 2) + 0xfe320000)
#define HEVC_ANC12_CANVAS_ADDR                     ((0x359c  << 2) + 0xfe320000)
#define HEVC_ANC13_CANVAS_ADDR                     ((0x359d  << 2) + 0xfe320000)
#define HEVC_ANC14_CANVAS_ADDR                     ((0x359e  << 2) + 0xfe320000)
#define HEVC_ANC15_CANVAS_ADDR                     ((0x359f  << 2) + 0xfe320000)
#define HEVC_ANC16_CANVAS_ADDR                     ((0x35a0  << 2) + 0xfe320000)
#define HEVC_ANC17_CANVAS_ADDR                     ((0x35a1  << 2) + 0xfe320000)
#define HEVC_ANC18_CANVAS_ADDR                     ((0x35a2  << 2) + 0xfe320000)
#define HEVC_ANC19_CANVAS_ADDR                     ((0x35a3  << 2) + 0xfe320000)
#define HEVC_ANC20_CANVAS_ADDR                     ((0x35a4  << 2) + 0xfe320000)
#define HEVC_ANC21_CANVAS_ADDR                     ((0x35a5  << 2) + 0xfe320000)
#define HEVC_ANC22_CANVAS_ADDR                     ((0x35a6  << 2) + 0xfe320000)
#define HEVC_ANC23_CANVAS_ADDR                     ((0x35a7  << 2) + 0xfe320000)
#define HEVC_ANC24_CANVAS_ADDR                     ((0x35a8  << 2) + 0xfe320000)
#define HEVC_ANC25_CANVAS_ADDR                     ((0x35a9  << 2) + 0xfe320000)
#define HEVC_ANC26_CANVAS_ADDR                     ((0x35aa  << 2) + 0xfe320000)
#define HEVC_ANC27_CANVAS_ADDR                     ((0x35ab  << 2) + 0xfe320000)
#define HEVC_ANC28_CANVAS_ADDR                     ((0x35ac  << 2) + 0xfe320000)
#define HEVC_ANC29_CANVAS_ADDR                     ((0x35ad  << 2) + 0xfe320000)
#define HEVC_ANC30_CANVAS_ADDR                     ((0x35ae  << 2) + 0xfe320000)
#define HEVC_ANC31_CANVAS_ADDR                     ((0x35af  << 2) + 0xfe320000)
#define HEVC_DBKR_CANVAS_ADDR                      ((0x35b0  << 2) + 0xfe320000)
#define HEVC_DBKW_CANVAS_ADDR                      ((0x35b1  << 2) + 0xfe320000)
#define HEVC_REC_CANVAS_ADDR                       ((0x35b2  << 2) + 0xfe320000)
//28:24, read/write, current canvas idx, used in h264 only now
//23:0, read only, current canvas address, 23:16, Cr canvas addr, 15:8, Cb canvas addr, 7:0, Y  canvas addr
#define HEVC_CURR_CANVAS_CTRL                      ((0x35b3  << 2) + 0xfe320000)
#define HEVC_MDEC_PIC_DC_THRESH                    ((0x35b8  << 2) + 0xfe320000)
#define HEVC_MDEC_PICR_BUF_STATUS                  ((0x35b9  << 2) + 0xfe320000)
#define HEVC_MDEC_PICW_BUF_STATUS                  ((0x35ba  << 2) + 0xfe320000)
#define HEVC_MCW_DBLK_WRRSP_CNT                    ((0x35bb  << 2) + 0xfe320000)
#define HEVC_MC_MBBOT_WRRSP_CNT                    ((0x35bc  << 2) + 0xfe320000)
#define HEVC_MDEC_PICW_BUF2_STATUS                 ((0x35bd  << 2) + 0xfe320000)
#define HEVC_WRRSP_FIFO_PICW_DBK                   ((0x35be  << 2) + 0xfe320000)
#define HEVC_WRRSP_FIFO_PICW_MC                    ((0x35bf  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_0                          ((0x35c0  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_1                          ((0x35c1  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_2                          ((0x35c2  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_3                          ((0x35c3  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_4                          ((0x35c4  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_5                          ((0x35c5  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_6                          ((0x35c6  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_7                          ((0x35c7  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_8                          ((0x35c8  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_9                          ((0x35c9  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_A                          ((0x35ca  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_B                          ((0x35cb  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_C                          ((0x35cc  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_D                          ((0x35cd  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_E                          ((0x35ce  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_F                          ((0x35cf  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_G                          ((0x35d0  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_H                          ((0x35d1  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_I                          ((0x35d2  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_J                          ((0x35d3  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_K                          ((0x35d4  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_L                          ((0x35d5  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_M                          ((0x35d6  << 2) + 0xfe320000)
#define HEVC_AV_SCRATCH_N                          ((0x35d7  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_co_mb
// bit[21:16] A_id_co_mb
// bit[11:0] wrrsp_count_co_mb
#define HEVC_WRRSP_CO_MB                           ((0x35d8  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_dcac
// bit[21:16] A_id_dcac
// bit[11:0] wrrsp_count_dcac
#define HEVC_WRRSP_DCAC                            ((0x35d9  << 2) + 0xfe320000)
// bit[11:0] wrrsp_count_vld
#define HEVC_WRRSP_VLD                             ((0x35da  << 2) + 0xfe320000)
// doublew_cfg0[0];     //       Second Channel Enable, 1:Enable 0:Disable
// doublew_cfg0[3:1];   // [2:0] Endian Control for Luma
// doublew_cfg0[5:4];   // [1:0] Pixel sel by horizontal, 0x:1/2 10:left 11:right
// doublew_cfg0[7:6];   // [1:0] Pixel sel by vertical,   0x:1/2 10:up 11:down
// doublew_cfg0[8];     //       Size by horizontal, 0:original size 1: 1/2 shrunken size
// doublew_cfg0[9];     //       Size by vertical,   0:original size 1: 1/2 shrunken size
// doublew_cfg0[10];    //       1:Round 0:Truncation
// doublew_cfg0[11];    //       DMA Urgent
// doublew_cfg0[17:12]; // [5:0] DMA Burst Number
// doublew_cfg0[23:18]; // [5:0] DMA ID
// doublew_cfg0[26:24]; // [2:0] Endian Control for Chroma
// doublew_cfg0[27];    //       Source from, 1:MCW 0:DBLK
// doublew_cfg0[29:28]; // [1:0] 0x:select both top and bottom 10:select top 11:select bottom
// doublew_cfg0[30];    //       0:no merge 1:automatic merge
// doublew_cfg0[31];    //       0:Y addr no change 1:Y addr divided to half
#define HEVC_MDEC_DOUBLEW_CFG0                     ((0x35db  << 2) + 0xfe320000)
// doublew_cfg1[7:0];   // [7:0] DMA Canvas Address for Luma
// doublew_cfg1[15:8];  // [7:0] DMA Canvas Address for Chroma
// doublew_cfg1[16];    //       Disable 1st Write -
// doublew_cfg1[17];    //       Reverse to original version -
// doublew_cfg1[18];    //       DMA Address Mode - 0:Canvas Mode 1:Non-Canvas Mode
#define HEVC_MDEC_DOUBLEW_CFG1                     ((0x35dc  << 2) + 0xfe320000)
// doublew_cfg2[11:0];  //[11:0] vertical flip initial value
// doublew_cfg2[15];    //       vertical flip enable
// doublew_cfg2[24:16]; // [8:0] horizontal flip initial value
// doublew_cfg2[31];    //       horizontal flip enable
#define HEVC_MDEC_DOUBLEW_CFG2                     ((0x35dd  << 2) + 0xfe320000)
// doublew_cfg3[31:0];  //[31:0] non-canvas start address for Luma -
#define HEVC_MDEC_DOUBLEW_CFG3                     ((0x35de  << 2) + 0xfe320000)
// doublew_cfg4[31:0];  //[31:0] non-canvas start address for Chroma -
#define HEVC_MDEC_DOUBLEW_CFG4                     ((0x35df  << 2) + 0xfe320000)
// doublew_cfg5[12:0];  //[12:0] non-canvas picture width for Luma -
// doublew_cfg5[28:16]; //[12:0] non-canvas picture width for Chroma -
#define HEVC_MDEC_DOUBLEW_CFG5                     ((0x35e0  << 2) + 0xfe320000)
// doublew_cfg6: reserved
#define HEVC_MDEC_DOUBLEW_CFG6                     ((0x35e1  << 2) + 0xfe320000)
// doublew_cfg7: reserved
#define HEVC_MDEC_DOUBLEW_CFG7                     ((0x35e2  << 2) + 0xfe320000)
// doublew_status[11:0];//[11:0] wrrsp_count_doublew
// doublew_status[12];  //       doublew_status_busy
// doublew_status[13];  //       doublew_status_error
#define HEVC_MDEC_DOUBLEW_STATUS                   ((0x35e3  << 2) + 0xfe320000)
#define HEVC_MDEC_EXTIF_CFG0                       ((0x35e4  << 2) + 0xfe320000)
#define HEVC_MDEC_EXTIF_CFG1                       ((0x35e5  << 2) + 0xfe320000)
#define HEVC_MDEC_EXTIF_CFG2                       ((0x35e6  << 2) + 0xfe320000)
#define HEVC_MDEC_EXTIF_STS0                       ((0x35e7  << 2) + 0xfe320000)
#define HEVC_MDEC_PICW_BUFDW_CFG0                  ((0x35e8  << 2) + 0xfe320000)
#define HEVC_MDEC_PICW_BUFDW_CFG1                  ((0x35e9  << 2) + 0xfe320000)
#define HEVC_MDEC_CAV_LUT_DATAL                    ((0x35ea  << 2) + 0xfe320000)
#define HEVC_MDEC_CAV_LUT_DATAH                    ((0x35eb  << 2) + 0xfe320000)
#define HEVC_MDEC_CAV_LUT_ADDR                     ((0x35ec  << 2) + 0xfe320000)
#define HEVC_MDEC_CAV_CFG0                         ((0x35ed  << 2) + 0xfe320000)
#define HEVC_MDEC_CRCW                             ((0x35ee  << 2) + 0xfe320000)
#define HEVC_MDEC_PIC_DC_CTRL2                     ((0x35ef  << 2) + 0xfe320000)
#define HEVC_IS_NEW_PIC                            ((0x35f0  << 2) + 0xfe320000)
#define HEVC_AXI_ADDR_34                           ((0x35f1  << 2) + 0xfe320000)
//======================================
//  MC Control Register Bits
//
//======================================
// For bits, just copy the defines...don't translate to addresses
    //`define MC_RESET	    16'h0002
//======================================
//  MB Info Register Bits
//
//======================================
//======================================
//  MB Info Register Bits
//
//======================================
//========================================================================
// DBLK Register:  12'h950 - 12'h97f
//========================================================================
#define HEVC_DBLK_RST                              ((0x3550  << 2) + 0xfe320000)
#define HEVC_DBLK_CTRL                             ((0x3551  << 2) + 0xfe320000)
#define HEVC_DBLK_MB_WID_HEIGHT                    ((0x3552  << 2) + 0xfe320000)
#define HEVC_DBLK_STATUS                           ((0x3553  << 2) + 0xfe320000)
#define HEVC_DBLK_CMD_CTRL                         ((0x3554  << 2) + 0xfe320000)
#define HEVC_DBLK_MB_XY                            ((0x3555  << 2) + 0xfe320000)
#define HEVC_DBLK_QP                               ((0x3556  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_BHFILT                         ((0x3557  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_BHFILT_HIGH                    ((0x3558  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_BVFILT                         ((0x3559  << 2) + 0xfe320000)
#define HEVC_DBLK_CB_BFILT                         ((0x355a  << 2) + 0xfe320000)
#define HEVC_DBLK_CR_BFILT                         ((0x355b  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_HFILT                          ((0x355c  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_HFILT_HIGH                     ((0x355d  << 2) + 0xfe320000)
#define HEVC_DBLK_Y_VFILT                          ((0x355e  << 2) + 0xfe320000)
#define HEVC_DBLK_CB_FILT                          ((0x355f  << 2) + 0xfe320000)
#define HEVC_DBLK_CR_FILT                          ((0x3560  << 2) + 0xfe320000)
#define HEVC_DBLK_BETAX_QP_SEL                     ((0x3561  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL0                       ((0x3562  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL1                       ((0x3563  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL2                       ((0x3564  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL3                       ((0x3565  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL4                       ((0x3566  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL5                       ((0x3567  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL6                       ((0x3568  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL7                       ((0x3569  << 2) + 0xfe320000)
#define HEVC_DBLK_CLIP_CTRL8                       ((0x356a  << 2) + 0xfe320000)
#define HEVC_DBLK_STATUS1                          ((0x356b  << 2) + 0xfe320000)
#define HEVC_DBLK_GCLK_FREE                        ((0x356c  << 2) + 0xfe320000)
#define HEVC_DBLK_GCLK_OFF                         ((0x356d  << 2) + 0xfe320000)
#define HEVC_DBLK_AVSFLAGS                         ((0x356e  << 2) + 0xfe320000)
#define HEVC_DBLK_ERR_HANDLE                       ((0x356f  << 2) + 0xfe320000)
// bit 09:00  -- start mbx
// bit 25:16  -- start mby
// bit 31     -- mb_start
// bit 15:0
#define HEVC_DBLK_CBPY                             ((0x3570  << 2) + 0xfe320000)
// bit 11:8 -- deblk_cbpy_bottom
// bit 7:4 -- deblk_cbpy_left
// bit 3:0 -- deblk_cbpy_top
#define HEVC_DBLK_CBPY_ADJ                         ((0x3571  << 2) + 0xfe320000)
// bit 7:0 -- deblk_cbpc
#define HEVC_DBLK_CBPC                             ((0x3572  << 2) + 0xfe320000)
// bit 15 -- bottom_mb
// bit 14 -- left_mb
// bit 13 -- top_mb
// bit 12 -- reserved
// bit 11:8 -- deblk_cbpc_bottom
// bit 7:4 -- deblk_cbpc_left
// bit 3:0 -- deblk_cbpc_top
#define HEVC_DBLK_CBPC_ADJ                         ((0x3573  << 2) + 0xfe320000)
// bit 15:8 -- deblk_hmvd   -- {left_1, left_0, below_1, below_0, block3-0}
// bit 7:0 -- deblk_vmvd    -- {top_1, top_0, below_1, below_0, block3-0}
#define HEVC_DBLK_VHMVD                            ((0x3574  << 2) + 0xfe320000)
// bit 13:12 -- right_vmvd
// bit 11 -- right_above_vmvd
// bit 10 -- left_below_hmvd
// bit 9 -- disable_dblk_luma
// bit 8 -- disable_dblk_chroma
// bit 7 -- bBelowRefDiff
// bit 6 -- bLeftRefDiff
// bit 5 -- bAboveRefDiff
// bit 4 -- reserved
// bit 3 -- s_below
// bit 2 -- s_left
// bit 1 -- s_above
// bit 0 -- s
#define HEVC_DBLK_STRONG                           ((0x3575  << 2) + 0xfe320000)
// bit 14:10 -- PQUANT
// bit 9:5 -- left_PQUANT
// bit 4:0 -- top_PQUANT
#define HEVC_DBLK_RV8_QUANT                        ((0x3576  << 2) + 0xfe320000)
#define HEVC_DBLK_CBUS_HCMD2                       ((0x3577  << 2) + 0xfe320000)
#define HEVC_DBLK_CBUS_HCMD1                       ((0x3578  << 2) + 0xfe320000)
#define HEVC_DBLK_CBUS_HCMD0                       ((0x3579  << 2) + 0xfe320000)
#define HEVC_DBLK_VLD_HCMD2                        ((0x357a  << 2) + 0xfe320000)
#define HEVC_DBLK_VLD_HCMD1                        ((0x357b  << 2) + 0xfe320000)
#define HEVC_DBLK_VLD_HCMD0                        ((0x357c  << 2) + 0xfe320000)
#define HEVC_DBLK_OST_YBASE                        ((0x357d  << 2) + 0xfe320000)
#define HEVC_DBLK_OST_CBCRDIFF                     ((0x357e  << 2) + 0xfe320000)
//13:8 dblk thread ID and token
//5:0  dblk prearbiter burst num
#define HEVC_DBLK_CTRL1                            ((0x357f  << 2) + 0xfe320000)
// MCRCC_CTL1
// 31:3  <reserved[23:0]>
// 2     <cfg_field_pic>
// 1     <sw_rst>
// 0     <bypass_en>
#define HEVC_MCRCC_CTL1                            ((0x3580  << 2) + 0xfe320000)
// MCRCC_CTL2
// 31:24    <cfg_cache_anc01_c[7:0]>
// 23:16    <cfg_cache_anc01_y[7:0]>
// 15:8     <cfg_cache_anc00_c[7:0]>
// 7:0      <cfg_cache_anc00_y[7:0]>
#define HEVC_MCRCC_CTL2                            ((0x3581  << 2) + 0xfe320000)
// MCRCC_CTL3
// 31:24    <cfg_cache_anc11_c[7:0]>
// 23:16    <cfg_cache_anc11_y[7:0]>
// 15:8     <cfg_cache_anc10_c[7:0]>
// 7:0      <cfg_cache_anc10_y[7:0]>
#define HEVC_MCRCC_CTL3                            ((0x3582  << 2) + 0xfe320000)
// bit[31:10] reserved
// bit[9:0] sw_clock_gating control
// [9] vdec clk_en for assist and cbus.
// [8] vdec clk_en for ddr
// [7] vdec clk_en for vcpu
// [6] vdec clk_en for assist
// [5] vdec clk_en for dblk
// [4] vdec clk_en for iqidct
// [3] vdec clk_en for mc
// [2] vdec clk_en for pic_dc
// [1] vdec clk_en for psc
// [0] vdec clk_en for vld
#define HEVC_GCLK_EN                               ((0x3583  << 2) + 0xfe320000)
// [0]  Reserved
// [1]  Reserved
// [2]  Reset assist, mdec's CBUS
// [3]  Reset mdec's VLD
// [4]  Reset mdec's VLD
// [5]  Reset mdec's VLD
// [6]  Reset mdec's IQIDCT
// [7]  Reset mdec's MC
// [8]  Reset mdec's DBLK
// [9]  Reset mdec's PIC_DC
// [10] Reset mdec's Pscale
// [11] Reset vcpu's MCPU
// [12] Reset vcpu's CCPU
// [13] Reset mmc_pre_arb
#define HEVC_MDEC_SW_RESET                         ((0x3584  << 2) + 0xfe320000)
// [0]      dblkmerge_bypass
// [2:1]    picture_structure
// [3]      is_mbaff_frame
// [5:4]    canvas_write_mode
// [6]      Reserved
// [7]      write_mask_redge
// [31:6]   Reserved
#define HEVC_MDEC_DBLKWMERGE_CTRL0                 ((0x3585  << 2) + 0xfe320000)
// [12:0]   dblkwmerge_pic_w
// [15:13]  Reserved
// [28:16]  dblkwmerge_pic_h
// [31:29]  Reserved
#define HEVC_MDEC_DBLKWMERGE_CTRL1                 ((0x3586  << 2) + 0xfe320000)
//DBLK last address 12'h97f
//
// Closing file:  mdec_regs.h
//
//
// Reading file:  vld_regs.h
//
//========================================================================
//  VLD module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VLD_CBUS_BASE = 0x16
// -----------------------------------------------
#define HCODEC_VLD_STATUS_CTRL                     ((0x1600  << 2) + 0xfe320000)
//
// bit 15 -- use_separate_c_path
// bit 14 -- reserved
// bit 13 -- h264_co_mb_wr_busy
// bit 12 -- vld_error_protect
// bit 11 -- m4_mv_qpixel
// bit 10 -- use_old_shift_en
// bit 9 -- output_mv_not_pmv
// bit 8:5 -- force_zigzag
// bit 4 -- force_zigzag_en
// bit 3 -- disable_viff_anempty_int
// bit 2 -- disable_m2_ac_coeff_one_cycle
// bit 1 -- forced_reset  force reset pmv
// bit 0 -- mpeg_type  0:mpeg1 1: mpeg2
#define HCODEC_MPEG1_2_REG                         ((0x1601  << 2) + 0xfe320000)
#define HCODEC_F_CODE_REG                          ((0x1602  << 2) + 0xfe320000)
#define HCODEC_PIC_HEAD_INFO                       ((0x1603  << 2) + 0xfe320000)
#define HCODEC_SLICE_VER_POS_PIC_TYPE              ((0x1604  << 2) + 0xfe320000)
#define HCODEC_QP_VALUE_REG                        ((0x1605  << 2) + 0xfe320000)
#define HCODEC_MBA_INC                             ((0x1606  << 2) + 0xfe320000)
#define HCODEC_MB_MOTION_MODE                      ((0x1607  << 2) + 0xfe320000)
//`define PACKET_BYTE_COUNT   8'h08
// bit 15 -- force_search_startcode_en
// bit 14 -- int_cpu_when_error (before do anything)
// bit 13 -- vld_error_reset
// bit 12 -- return_on_slice_header
// bit 6 -- jpeg_ff00_en
// bit 5:0 -- vld_power_ctl
#define HCODEC_POWER_CTL_VLD                       ((0x1608  << 2) + 0xfe320000)
#define HCODEC_MB_WIDTH                            ((0x1609  << 2) + 0xfe320000)
#define HCODEC_SLICE_QP                            ((0x160a  << 2) + 0xfe320000)
// `define MB_X_MB_Y           8'h0b   /* current MBX and MBY                  */
#define HCODEC_PRE_START_CODE                      ((0x160b  << 2) + 0xfe320000)
#define HCODEC_SLICE_START_BYTE_01                 ((0x160c  << 2) + 0xfe320000)
#define HCODEC_SLICE_START_BYTE_23                 ((0x160d  << 2) + 0xfe320000)
#define HCODEC_RESYNC_MARKER_LENGTH                ((0x160e  << 2) + 0xfe320000)
// bit[6:5] - frame/field info, 01 - top, 10 - bottom, 11 - frame
// bit[4:0] - buffer ID
// L0_BUFF_ID_0, L0_BUFF_ID_1, L1_BUFF_ID_0, L1_BUFF_ID_1
#define HCODEC_DECODER_BUFFER_INFO                 ((0x160f  << 2) + 0xfe320000)
#define HCODEC_FST_FOR_MV_X                        ((0x1610  << 2) + 0xfe320000)
#define HCODEC_FST_FOR_MV_Y                        ((0x1611  << 2) + 0xfe320000)
#define HCODEC_SCD_FOR_MV_X                        ((0x1612  << 2) + 0xfe320000)
#define HCODEC_SCD_FOR_MV_Y                        ((0x1613  << 2) + 0xfe320000)
#define HCODEC_FST_BAK_MV_X                        ((0x1614  << 2) + 0xfe320000)
#define HCODEC_FST_BAK_MV_Y                        ((0x1615  << 2) + 0xfe320000)
#define HCODEC_SCD_BAK_MV_X                        ((0x1616  << 2) + 0xfe320000)
#define HCODEC_SCD_BAK_MV_Y                        ((0x1617  << 2) + 0xfe320000)
// Bit 31 -- h264_non_intra_set_IntraType_need (READ Only)
// Bit[30:27] -- Reserved
// Bit 27 -- disable_one_cycle_vld_data_finished_fix
// Bit 26 -- int_wait_non_intra_set_finish
// Bit 25 -- IntraTypeLeft_use_vcw2f
// Bit 24 -- spatial_scale_no_update_when_f_invalid
// Bit 23 -- spatial_scale_no_update_when_f_zero
// Bit 22 -- pure_jpeg_hw_en
// Bit 21 -- auto_read_AC_COEFF
// Bit 20 -- fast_jpeg_hw_en
// Bit 19 -- vld_swap_reset
// Bit 18 -- set_vld_state
// Bit 17:12 -- set_vld_state_data
// Bit 11 -- set_stcode_state
// Bit 10:9 -- set_stcode_state_data
// Bit 8 -- decoder_parameter_reset
// Bit 7:4 -- read_buffer_interlace  0-progressive, 1-interlace, used in VC1
// bit 3 -- disable_new_stcode_search_fix // From GXM
// bit 2 -- weighting_prediction
// bit 1 -- mb_weighting_flag
// bit 0 -- slice_weighting_flag
#define HCODEC_VLD_DECODE_CONTROL                  ((0x1618  << 2) + 0xfe320000)
// bit[15:0] - vld_jpeg_tab_addr
#define HCODEC_VLD_JPEG_TAB_ADDR                   ((0x1619  << 2) + 0xfe320000)
#define HCODEC_VIFF_BIT_CNT                        ((0x161a  << 2) + 0xfe320000)
#define HCODEC_BYTE_ALIGN_PEAK_HI                  ((0x161b  << 2) + 0xfe320000)
#define HCODEC_BYTE_ALIGN_PEAK_LO                  ((0x161c  << 2) + 0xfe320000)
#define HCODEC_NEXT_ALIGN_PEAK                     ((0x161d  << 2) + 0xfe320000)
// bit 31    : byte_aligned_zero_23_from_org // From GXM
// bit 30    : force_shift_out_drop_flag_zero // From GXM
// bit 29    : en_st_protect_from_org // From GXM
// bit 28    : enable_halt_decode_start_voff
// bit 27    : disable_C_pred_check
// bit 26    : disable_I4_pred_check
// bit 25    : disable_I16_pred_check
// bit 24    : check_avs_1st_drop
// bit 23    : enable_cabac_protect // From GXM
// bit 22    : enable_avs_drop_more
// bit 21    : reset_avs_drop_ptr
// bit 20    : reset_cabac_use_next_at_end_req
// bit 19    : vc1_inv_intra_co_mb_ref_rd
// bit 18    : vc1_inv_co_mb_ref_rd
// bit 17    : vc1_inv_intra_co_mb_ref_wr
// bit 16    : vc1_inv_co_mb_ref_wr
// bit 15    : disable_mv_cal_begin_only
// bit 14    : avs_drop_enable
// bit 13:12 : avs_drop_ptr
// bit 11:8  : avs_demu_ctl_reg
// bit 7 : avs_enable
// bit 6 : disable_dblk_hcmd
// bit 5 : disable_mc_hcmd
// bit 4 : first_mode3_set enable
// bit 3 : first_mode3
// bit 2:1 : vc1_profile  0-SP, 1-MP, 2-reserved, 3-AP
// bit 0   : vc1_enable
#define HCODEC_VC1_CONTROL_REG                     ((0x161e  << 2) + 0xfe320000)
#define HCODEC_PMV1_X                              ((0x1620  << 2) + 0xfe320000)
#define HCODEC_PMV1_Y                              ((0x1621  << 2) + 0xfe320000)
#define HCODEC_PMV2_X                              ((0x1622  << 2) + 0xfe320000)
#define HCODEC_PMV2_Y                              ((0x1623  << 2) + 0xfe320000)
#define HCODEC_PMV3_X                              ((0x1624  << 2) + 0xfe320000)
#define HCODEC_PMV3_Y                              ((0x1625  << 2) + 0xfe320000)
#define HCODEC_PMV4_X                              ((0x1626  << 2) + 0xfe320000)
#define HCODEC_PMV4_Y                              ((0x1627  << 2) + 0xfe320000)
// Can't use the same address for different defines
// Therefore, create a single define that covers both
// Only appears to be used in micro-code since the VLD hardware is
// hard coded.
// `define M4_TABLE_SELECT     8'h28  // Does this exist in HW ? Added from register_mp2.h
// `define M4_TABLE_OUTPUT     8'h28  // Does this exist in HW ? Added from register_mp2.h
#define HCODEC_M4_TABLE_SELECT                     ((0x1628  << 2) + 0xfe320000)
#define HCODEC_M4_CONTROL_REG                      ((0x1629  << 2) + 0xfe320000)
#define HCODEC_BLOCK_NUM                           ((0x162a  << 2) + 0xfe320000)
#define HCODEC_PATTERN_CODE                        ((0x162b  << 2) + 0xfe320000)
#define HCODEC_MB_INFO                             ((0x162c  << 2) + 0xfe320000)
#define HCODEC_VLD_DC_PRED                         ((0x162d  << 2) + 0xfe320000)
#define HCODEC_VLD_ERROR_MASK                      ((0x162e  << 2) + 0xfe320000)
#define HCODEC_VLD_DC_PRED_C                       ((0x162f  << 2) + 0xfe320000)
#define HCODEC_LAST_SLICE_MV_ADDR                  ((0x1630  << 2) + 0xfe320000)
#define HCODEC_LAST_MVX                            ((0x1631  << 2) + 0xfe320000)
#define HCODEC_LAST_MVY                            ((0x1632  << 2) + 0xfe320000)
#define HCODEC_VLD_C38                             ((0x1638  << 2) + 0xfe320000)
#define HCODEC_VLD_C39                             ((0x1639  << 2) + 0xfe320000)
#define HCODEC_VLD_STATUS                          ((0x163a  << 2) + 0xfe320000)
#define HCODEC_VLD_SHIFT_STATUS                    ((0x163b  << 2) + 0xfe320000)
// `define VLD_SHIFT_INFO      8'h3b  // Does this exist in HW ? used in $ucode/mpeg4
#define HCODEC_VOFF_STATUS                         ((0x163c  << 2) + 0xfe320000)
#define HCODEC_VLD_C3D                             ((0x163d  << 2) + 0xfe320000)
#define HCODEC_VLD_DBG_INDEX                       ((0x163e  << 2) + 0xfe320000)
// vld_buff_info -- (index == 0)
// Bit11]    halt_decode_start_voff
// Bit10]    C_pred_error
// Bit[9]    I4_pred_error
// Bit[8]    I16_pred_error
// Bit[7:6]  mv_UR_ready_cnt;
// Bit[5]  vld_wr_idx
// Bit[4]  iq_rd_idx
// Bit[3]  vld_vi_block_rdy_1
// Bit[2]  vld_vi_block_rdy_2
// Bit[1]  voff_empty_1
// Bit[0]  voff_empty_2
// cabac_buff_info_0 -- (index == 1)
// Bit[31] shift_data_ready
// Bit[30:29] Reserved
// Bit[28:24] cabac_buffer_ptr
// Bit[23:0] cabac_buffer
// cabac_buff_info_1 -- (index == 2)
// Bit[31:29] Reserved
// Bit[28:20] Drange
// Bit[19:16] bin_count_4
// Bit[15:13] Reserved
// Bit[12:6] context_mem_do
// Bit[5:3] coeff_state
// Bit[2:0] mvd_state
// h264_mv_present -- (index == 3)
// Bit[31:16] mv_present_l0
// Bit[15:0] mv_present_l1
// h264_mv_cal_info_0 -- (index == 4)
// [31:28] mv_cal_state
// [27:24] direct_spatial_cnt
// Bit[23:21] Reserved
// Bit[20] mv_UR_ready_for_mv_cal
// Bit[19] co_mb_mem_ready_for_mv_cal
// Bit[18] mc_dblk_cmd_if_busy
// Bit[17] h264_co_mb_wr_busy
// Bit[16] H264_cbp_blk_ready
// Bit[15] mc_hcmd_rrdy
// Bit[14] mc_hcmd_srdy
// Bit[13] mc_cmd_if_ready
// Bit[12] mc_hcmd_mv_available
// Bit[11:8] mc_cmd_if_state
// Bit[7] dblk_hcmd_rrdy
// Bit[6] dblk_hcmd_srdy
// Bit[5] dblk_cmd_if_ready
// Bit[4] dblk_hcmd_mv_available
// Bit[3:0] dblk_cmd_if_state
// h264_mv_cal_info_1 -- (index == 5)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l0
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l0
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l0
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l0
// h264_mv_cal_info_2 -- (index == 6)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l1
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l1
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l1
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l1
// h264_co_mb_info -- (index == 7)
// Bit[31:26] Reserved
// Bit[25] mv_scale_cal_busy
// Bit[24:20] co_mv_count
// Bit[19:16] co_mv_process_state
// Bit[15] h264_co_mb_rd_busy
// Bit[15] h264_co_mb_rd_ready
// Bit[13:12] co_mv_transfer_block_cnt
// Bit[11:8] co_mv_transfer_ptr
// Bit[7] co_mv_POC_l1_busy
// Bit[6] h264_weight_scale_cal_en
// Bit[5] weight_cal_busy
// Bit[4] weight_cal_not_finished
// Bit[3:0] weight_process_state
#define HCODEC_VLD_DBG_DATA                        ((0x163f  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO DDR Interface
// --------------------------------------------
// The VIFIFO start pointer into DDR memory is a 32-bit number
// The Start pointer will automatically be truncated to land on
// an 8-byte boundary.  That is, bits [2:0] = 0;
#define HCODEC_VLD_MEM_VIFIFO_START_PTR            ((0x1640  << 2) + 0xfe320000)
// The current pointer points so some location between the START and END
// pointers.  The current pointer is a BYTE pointer.  That is, you can
// point to any BYTE address within the START/END range
#define HCODEC_VLD_MEM_VIFIFO_CURR_PTR             ((0x1641  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_VIFIFO_END_PTR              ((0x1642  << 2) + 0xfe320000)
// bit[31]    viff_halt_int_en
// bit[30]    viff_halt_read_enable
// bit[29:26] reserved
// bit[25:16] viff_halt_int_bytes
// bit[15:10] reserved
// bit[9:0]   bytes_available
#define HCODEC_VLD_MEM_VIFIFO_BYTES_AVAIL          ((0x1643  << 2) + 0xfe320000)
// VIFIFO FIFO Control
// bit  [31:24] viff_empty_int_enable_cpu[7:0]
// bit  [23:16] viff_empty_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER < 0x400 Bytes
//   -bit 22 Video BUFFER < 0x200 Bytes
//   -bit 21 Video BUFFER < 0x100 Bytes
//   -bit 20 Video BUFFER < 0x80 Bytes
//   -bit 19 Video BUFFER < 0x40 Bytes
//   -bit 18 Video BUFFER < 0x20 Bytes
//   -bit 17 vififo  < 16 double words
//   -bit 16 vififo  < 8 double words
// bit  [15:13] unused
// bit  [12]    A_urgent
// bit  [11]    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request
// bit  [10]    use_level       Set this bit to 1 to enable filling of the FIFO controlled by the buffer
//                              level control.  If this bit is 0, then use bit[1] to control the enabling of filling
// bit  [9]     Data Ready.     This bit is set when data can be popped
// bit  [8]     fill busy       This bit will be high when we're fetching data from the DDR memory
//                              To reset this module, set cntl_enable = 0, and then wait for busy = 0.
//                              After that you can pulse cntl_init to start over
// bit  [7]     init_with_cntl_init
// bit  [6]     reserved
// bits [5:3]   endian:         see $lib/rtl/ddr_endian.v
// bit  [2]     cntl_empty_en   Set to 1 to enable reading the DDR memory FIFO
//                              Set cntl_empty_en = cntl_fill_en = 0 when pulsing cntl_init
// bit  [1]     cntl_fill_en    Set to 1 to enable reading data from DDR memory
// bit  [0]     cntl_init:      After setting the read pointers, sizes, channel masks
//                              and read masks, set this bit to 1 and then to 0
//                              NOTE:  You don't need to pulse cntl_init if only the start address is
//                              being changed
#define HCODEC_VLD_MEM_VIFIFO_CONTROL              ((0x1644  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO Buffer Level Manager
// --------------------------------------------
#define HCODEC_VLD_MEM_VIFIFO_WP                   ((0x1645  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_VIFIFO_RP                   ((0x1646  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_VIFIFO_LEVEL                ((0x1647  << 2) + 0xfe320000)
//
// bit  [8]     use_parser_video2_wp
// bit  [7]     vbuf2_out_manual
// bit  [6]     vbuf_out_manual
// bit  [5]     empty (ReadOnly)
// bit  [4]     full (ReadOnly)
// bit  [3:2]   reserved
// bit  [1]     manual mode     Set to 1 for manual write pointer mode
// bit  [0]     Init            Set high then low after everything has been initialized
#define HCODEC_VLD_MEM_VIFIFO_BUF_CNTL             ((0x1648  << 2) + 0xfe320000)
// bit 31:16 -- drop_bytes
// bit 15:14 -- drop_status (Read-Only)
// bit 13:12 -- sync_match_position (Read-Only)
// bit 11:6 -- reserved
// bit 5:4 -- TIME_STAMP_NUMBER, 0-32bits, 1-64bits, 2-96bits, 3-128bits
// bit 3 -- stamp_soft_reset
// bit 2 -- TIME_STAMP_length_enable
// bit 1 -- TIME_STAMP_sync64_enable
// bit 0 -- TIME_STAMP_enable
#define HCODEC_VLD_TIME_STAMP_CNTL                 ((0x1649  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_0
#define HCODEC_VLD_TIME_STAMP_SYNC_0               ((0x164a  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_1
#define HCODEC_VLD_TIME_STAMP_SYNC_1               ((0x164b  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_0
#define HCODEC_VLD_TIME_STAMP_0                    ((0x164c  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_1
#define HCODEC_VLD_TIME_STAMP_1                    ((0x164d  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_2
#define HCODEC_VLD_TIME_STAMP_2                    ((0x164e  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_3
#define HCODEC_VLD_TIME_STAMP_3                    ((0x164f  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_LENGTH
#define HCODEC_VLD_TIME_STAMP_LENGTH               ((0x1650  << 2) + 0xfe320000)
// bit 15:0 vififo_rd_count
#define HCODEC_VLD_MEM_VIFIFO_WRAP_COUNT           ((0x1651  << 2) + 0xfe320000)
// bit 29:24 A_brst_num
// bit 21:16 A_id
// bit 15:0 level_hold
#define HCODEC_VLD_MEM_VIFIFO_MEM_CTL              ((0x1652  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_VBUF_RD_PTR                 ((0x1653  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_VBUF2_RD_PTR                ((0x1654  << 2) + 0xfe320000)
#define HCODEC_VLD_MEM_SWAP_ADDR                   ((0x1655  << 2) + 0xfe320000)
// bit[23:16] - swap_d_count (Read Only)
// bit[15:8]  - swap_a_count (Read Only)
// bit [7] - swap busy (Read Only)
// bit [6:2] - reserved
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - swap active
#define HCODEC_VLD_MEM_SWAP_CTL                    ((0x1656  << 2) + 0xfe320000)
// bit[12]  -- zero_use_cbp_blk
// bit[11]  -- mv_use_abs (only calculate abs)
// bit[10]  -- mv_use_simple_mode (every size count has same weight)
// bit[9]   -- use_simple_mode (every size count has same weight)
// bit[8]   -- reseet_all_count // write only
// bit[7:5] Reserved
// bit[4:0] pic_quality_rd_idx
#define HCODEC_VDEC_PIC_QUALITY_CTRL               ((0x1657  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- blk88_y_count // 4k will use 20 bits
//   1  -- qp_y_sum // 4k use 27 bits
//   2  -- intra_y_oount // 4k use 20 bits
//   3  -- skipped_y_count // 4k use 20 bits
//   4  -- coeff_non_zero_y_count // 4k use 20 bits
//   5  -- blk66_c_count // 4k will use 20 bits
//   6  -- qp_c_sum // 4k use 26 bits
//   7  -- intra_c_oount // 4k use 20 bits
//   8  -- skipped_cu_c_count // 4k use 20 bits
//   9  -- coeff_non_zero_c_count // 4k use 20 bits
//  10  -- { 1'h0, qp_c_max[6:0], 1'h0, qp_c_min[6:0], 1'h0, qp_y_max[6:0], 1'h0, qp_y_min[6:0]}
//  11  -- blk22_mv_count
//  12  -- {mvy_L1_count[39:32], mvx_L1_count[39:32], mvy_L0_count[39:32], mvx_L0_count[39:32]}
//  13  -- mvx_L0_count[31:0]
//  14  -- mvy_L0_count[31:0]
//  15  -- mvx_L1_count[31:0]
//  16  -- mvy_L1_count[31:0]
//  17  -- {mvx_L0_max, mvx_L0_min} // format : {sign, abs[14:0]}
//  18  -- {mvy_L0_max, mvy_L0_min}
//  19  -- {mvx_L1_max, mvx_L1_min}
//  20  -- {mvy_L1_max, mvy_L1_min}
#define HCODEC_VDEC_PIC_QUALITY_DATA               ((0x1658  << 2) + 0xfe320000)
// 31:0 vdec_stream_crc
#define HCODEC_VDEC_STREAM_CRC                     ((0x1659  << 2) + 0xfe320000)
// 31:0  h264_buff_start_addr
#define HCODEC_VDEC_H264_TOP_BUFF_START            ((0x165a  << 2) + 0xfe320000)
// 31:24 top_read_hole ( *16 bytes)
// 23    h264_top_urgent
// 22    read_has_priority
// 21    read_wait_wrrsp (For tiny frame size)
// 20:18 reserved
// 17    h264_top_mode    // 0:16bytes, 1:32bytes
// 16    h264_hw_top_enable
// 15:0  h264_buff_size
#define HCODEC_VDEC_H264_TOP_CFG                   ((0x165b  << 2) + 0xfe320000)
// 31:16 h264_top_rd_offset
// 15:0  h264_top_wr_offset
#define HCODEC_VDEC_H264_TOP_OFFSET                ((0x165c  << 2) + 0xfe320000)
// 31:24 h264_top_wrrsp
// 23:16 top_pop_mb_count
// 15:7  reserved
// 6     h264_top_load_pending_2   (ReadOnly)
// 5     h264_top_load_pending_1   (ReadOnly)
// 4     h264_top_store_pending   (ReadOnly)
// 3     need_write   (ReadOnly)
// 2     need_read    (ReadOnly)
// 1     A_write      (ReadOnly)
// 0     A_req (busy) (ReadOnly)
#define HCODEC_VDEC_H264_TOP_CTRL                  ((0x165d  << 2) + 0xfe320000)
// crc check
#define HCODEC_VDEC_VLD_CRC_CTL                    ((0x1660  << 2) + 0xfe320000)
#define HCODEC_VDEC_VLD_CRC_SEED                   ((0x1661  << 2) + 0xfe320000)
#define HCODEC_VDEC_VLD_CRC                        ((0x1662  << 2) + 0xfe320000)
//
// Closing file:  vld_regs.h
//
//
// Reading file:  vld_regs.h
//
//========================================================================
//  VLD module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VLD_CBUS_BASE = 0x16
// -----------------------------------------------
#define VDEC2_VLD_STATUS_CTRL                      ((0x1600  << 2) + 0xfe320000)
//
// bit 15 -- use_separate_c_path
// bit 14 -- reserved
// bit 13 -- h264_co_mb_wr_busy
// bit 12 -- vld_error_protect
// bit 11 -- m4_mv_qpixel
// bit 10 -- use_old_shift_en
// bit 9 -- output_mv_not_pmv
// bit 8:5 -- force_zigzag
// bit 4 -- force_zigzag_en
// bit 3 -- disable_viff_anempty_int
// bit 2 -- disable_m2_ac_coeff_one_cycle
// bit 1 -- forced_reset  force reset pmv
// bit 0 -- mpeg_type  0:mpeg1 1: mpeg2
#define VDEC2_MPEG1_2_REG                          ((0x1601  << 2) + 0xfe320000)
#define VDEC2_F_CODE_REG                           ((0x1602  << 2) + 0xfe320000)
#define VDEC2_PIC_HEAD_INFO                        ((0x1603  << 2) + 0xfe320000)
#define VDEC2_SLICE_VER_POS_PIC_TYPE               ((0x1604  << 2) + 0xfe320000)
#define VDEC2_QP_VALUE_REG                         ((0x1605  << 2) + 0xfe320000)
#define VDEC2_MBA_INC                              ((0x1606  << 2) + 0xfe320000)
#define VDEC2_MB_MOTION_MODE                       ((0x1607  << 2) + 0xfe320000)
//`define PACKET_BYTE_COUNT   8'h08
// bit 15 -- force_search_startcode_en
// bit 14 -- int_cpu_when_error (before do anything)
// bit 13 -- vld_error_reset
// bit 12 -- return_on_slice_header
// bit 6 -- jpeg_ff00_en
// bit 5:0 -- vld_power_ctl
#define VDEC2_POWER_CTL_VLD                        ((0x1608  << 2) + 0xfe320000)
#define VDEC2_MB_WIDTH                             ((0x1609  << 2) + 0xfe320000)
#define VDEC2_SLICE_QP                             ((0x160a  << 2) + 0xfe320000)
// `define MB_X_MB_Y           8'h0b   /* current MBX and MBY                  */
#define VDEC2_PRE_START_CODE                       ((0x160b  << 2) + 0xfe320000)
#define VDEC2_SLICE_START_BYTE_01                  ((0x160c  << 2) + 0xfe320000)
#define VDEC2_SLICE_START_BYTE_23                  ((0x160d  << 2) + 0xfe320000)
#define VDEC2_RESYNC_MARKER_LENGTH                 ((0x160e  << 2) + 0xfe320000)
// bit[6:5] - frame/field info, 01 - top, 10 - bottom, 11 - frame
// bit[4:0] - buffer ID
// L0_BUFF_ID_0, L0_BUFF_ID_1, L1_BUFF_ID_0, L1_BUFF_ID_1
#define VDEC2_DECODER_BUFFER_INFO                  ((0x160f  << 2) + 0xfe320000)
#define VDEC2_FST_FOR_MV_X                         ((0x1610  << 2) + 0xfe320000)
#define VDEC2_FST_FOR_MV_Y                         ((0x1611  << 2) + 0xfe320000)
#define VDEC2_SCD_FOR_MV_X                         ((0x1612  << 2) + 0xfe320000)
#define VDEC2_SCD_FOR_MV_Y                         ((0x1613  << 2) + 0xfe320000)
#define VDEC2_FST_BAK_MV_X                         ((0x1614  << 2) + 0xfe320000)
#define VDEC2_FST_BAK_MV_Y                         ((0x1615  << 2) + 0xfe320000)
#define VDEC2_SCD_BAK_MV_X                         ((0x1616  << 2) + 0xfe320000)
#define VDEC2_SCD_BAK_MV_Y                         ((0x1617  << 2) + 0xfe320000)
// Bit 31 -- h264_non_intra_set_IntraType_need (READ Only)
// Bit[30:27] -- Reserved
// Bit 27 -- disable_one_cycle_vld_data_finished_fix
// Bit 26 -- int_wait_non_intra_set_finish
// Bit 25 -- IntraTypeLeft_use_vcw2f
// Bit 24 -- spatial_scale_no_update_when_f_invalid
// Bit 23 -- spatial_scale_no_update_when_f_zero
// Bit 22 -- pure_jpeg_hw_en
// Bit 21 -- auto_read_AC_COEFF
// Bit 20 -- fast_jpeg_hw_en
// Bit 19 -- vld_swap_reset
// Bit 18 -- set_vld_state
// Bit 17:12 -- set_vld_state_data
// Bit 11 -- set_stcode_state
// Bit 10:9 -- set_stcode_state_data
// Bit 8 -- decoder_parameter_reset
// Bit 7:4 -- read_buffer_interlace  0-progressive, 1-interlace, used in VC1
// bit 3 -- disable_new_stcode_search_fix // From GXM
// bit 2 -- weighting_prediction
// bit 1 -- mb_weighting_flag
// bit 0 -- slice_weighting_flag
#define VDEC2_VLD_DECODE_CONTROL                   ((0x1618  << 2) + 0xfe320000)
// bit[15:0] - vld_jpeg_tab_addr
#define VDEC2_VLD_JPEG_TAB_ADDR                    ((0x1619  << 2) + 0xfe320000)
#define VDEC2_VIFF_BIT_CNT                         ((0x161a  << 2) + 0xfe320000)
#define VDEC2_BYTE_ALIGN_PEAK_HI                   ((0x161b  << 2) + 0xfe320000)
#define VDEC2_BYTE_ALIGN_PEAK_LO                   ((0x161c  << 2) + 0xfe320000)
#define VDEC2_NEXT_ALIGN_PEAK                      ((0x161d  << 2) + 0xfe320000)
// bit 31    : byte_aligned_zero_23_from_org // From GXM
// bit 30    : force_shift_out_drop_flag_zero // From GXM
// bit 29    : en_st_protect_from_org // From GXM
// bit 28    : enable_halt_decode_start_voff
// bit 27    : disable_C_pred_check
// bit 26    : disable_I4_pred_check
// bit 25    : disable_I16_pred_check
// bit 24    : check_avs_1st_drop
// bit 23    : enable_cabac_protect // From GXM
// bit 22    : enable_avs_drop_more
// bit 21    : reset_avs_drop_ptr
// bit 20    : reset_cabac_use_next_at_end_req
// bit 19    : vc1_inv_intra_co_mb_ref_rd
// bit 18    : vc1_inv_co_mb_ref_rd
// bit 17    : vc1_inv_intra_co_mb_ref_wr
// bit 16    : vc1_inv_co_mb_ref_wr
// bit 15    : disable_mv_cal_begin_only
// bit 14    : avs_drop_enable
// bit 13:12 : avs_drop_ptr
// bit 11:8  : avs_demu_ctl_reg
// bit 7 : avs_enable
// bit 6 : disable_dblk_hcmd
// bit 5 : disable_mc_hcmd
// bit 4 : first_mode3_set enable
// bit 3 : first_mode3
// bit 2:1 : vc1_profile  0-SP, 1-MP, 2-reserved, 3-AP
// bit 0   : vc1_enable
#define VDEC2_VC1_CONTROL_REG                      ((0x161e  << 2) + 0xfe320000)
#define VDEC2_PMV1_X                               ((0x1620  << 2) + 0xfe320000)
#define VDEC2_PMV1_Y                               ((0x1621  << 2) + 0xfe320000)
#define VDEC2_PMV2_X                               ((0x1622  << 2) + 0xfe320000)
#define VDEC2_PMV2_Y                               ((0x1623  << 2) + 0xfe320000)
#define VDEC2_PMV3_X                               ((0x1624  << 2) + 0xfe320000)
#define VDEC2_PMV3_Y                               ((0x1625  << 2) + 0xfe320000)
#define VDEC2_PMV4_X                               ((0x1626  << 2) + 0xfe320000)
#define VDEC2_PMV4_Y                               ((0x1627  << 2) + 0xfe320000)
// Can't use the same address for different defines
// Therefore, create a single define that covers both
// Only appears to be used in micro-code since the VLD hardware is
// hard coded.
// `define M4_TABLE_SELECT     8'h28  // Does this exist in HW ? Added from register_mp2.h
// `define M4_TABLE_OUTPUT     8'h28  // Does this exist in HW ? Added from register_mp2.h
#define VDEC2_M4_TABLE_SELECT                      ((0x1628  << 2) + 0xfe320000)
#define VDEC2_M4_CONTROL_REG                       ((0x1629  << 2) + 0xfe320000)
#define VDEC2_BLOCK_NUM                            ((0x162a  << 2) + 0xfe320000)
#define VDEC2_PATTERN_CODE                         ((0x162b  << 2) + 0xfe320000)
#define VDEC2_MB_INFO                              ((0x162c  << 2) + 0xfe320000)
#define VDEC2_VLD_DC_PRED                          ((0x162d  << 2) + 0xfe320000)
#define VDEC2_VLD_ERROR_MASK                       ((0x162e  << 2) + 0xfe320000)
#define VDEC2_VLD_DC_PRED_C                        ((0x162f  << 2) + 0xfe320000)
#define VDEC2_LAST_SLICE_MV_ADDR                   ((0x1630  << 2) + 0xfe320000)
#define VDEC2_LAST_MVX                             ((0x1631  << 2) + 0xfe320000)
#define VDEC2_LAST_MVY                             ((0x1632  << 2) + 0xfe320000)
#define VDEC2_VLD_C38                              ((0x1638  << 2) + 0xfe320000)
#define VDEC2_VLD_C39                              ((0x1639  << 2) + 0xfe320000)
#define VDEC2_VLD_STATUS                           ((0x163a  << 2) + 0xfe320000)
#define VDEC2_VLD_SHIFT_STATUS                     ((0x163b  << 2) + 0xfe320000)
// `define VLD_SHIFT_INFO      8'h3b  // Does this exist in HW ? used in $ucode/mpeg4
#define VDEC2_VOFF_STATUS                          ((0x163c  << 2) + 0xfe320000)
#define VDEC2_VLD_C3D                              ((0x163d  << 2) + 0xfe320000)
#define VDEC2_VLD_DBG_INDEX                        ((0x163e  << 2) + 0xfe320000)
// vld_buff_info -- (index == 0)
// Bit11]    halt_decode_start_voff
// Bit10]    C_pred_error
// Bit[9]    I4_pred_error
// Bit[8]    I16_pred_error
// Bit[7:6]  mv_UR_ready_cnt;
// Bit[5]  vld_wr_idx
// Bit[4]  iq_rd_idx
// Bit[3]  vld_vi_block_rdy_1
// Bit[2]  vld_vi_block_rdy_2
// Bit[1]  voff_empty_1
// Bit[0]  voff_empty_2
// cabac_buff_info_0 -- (index == 1)
// Bit[31] shift_data_ready
// Bit[30:29] Reserved
// Bit[28:24] cabac_buffer_ptr
// Bit[23:0] cabac_buffer
// cabac_buff_info_1 -- (index == 2)
// Bit[31:29] Reserved
// Bit[28:20] Drange
// Bit[19:16] bin_count_4
// Bit[15:13] Reserved
// Bit[12:6] context_mem_do
// Bit[5:3] coeff_state
// Bit[2:0] mvd_state
// h264_mv_present -- (index == 3)
// Bit[31:16] mv_present_l0
// Bit[15:0] mv_present_l1
// h264_mv_cal_info_0 -- (index == 4)
// [31:28] mv_cal_state
// [27:24] direct_spatial_cnt
// Bit[23:21] Reserved
// Bit[20] mv_UR_ready_for_mv_cal
// Bit[19] co_mb_mem_ready_for_mv_cal
// Bit[18] mc_dblk_cmd_if_busy
// Bit[17] h264_co_mb_wr_busy
// Bit[16] H264_cbp_blk_ready
// Bit[15] mc_hcmd_rrdy
// Bit[14] mc_hcmd_srdy
// Bit[13] mc_cmd_if_ready
// Bit[12] mc_hcmd_mv_available
// Bit[11:8] mc_cmd_if_state
// Bit[7] dblk_hcmd_rrdy
// Bit[6] dblk_hcmd_srdy
// Bit[5] dblk_cmd_if_ready
// Bit[4] dblk_hcmd_mv_available
// Bit[3:0] dblk_cmd_if_state
// h264_mv_cal_info_1 -- (index == 5)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l0
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l0
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l0
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l0
// h264_mv_cal_info_2 -- (index == 6)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l1
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l1
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l1
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l1
// h264_co_mb_info -- (index == 7)
// Bit[31:26] Reserved
// Bit[25] mv_scale_cal_busy
// Bit[24:20] co_mv_count
// Bit[19:16] co_mv_process_state
// Bit[15] h264_co_mb_rd_busy
// Bit[15] h264_co_mb_rd_ready
// Bit[13:12] co_mv_transfer_block_cnt
// Bit[11:8] co_mv_transfer_ptr
// Bit[7] co_mv_POC_l1_busy
// Bit[6] h264_weight_scale_cal_en
// Bit[5] weight_cal_busy
// Bit[4] weight_cal_not_finished
// Bit[3:0] weight_process_state
#define VDEC2_VLD_DBG_DATA                         ((0x163f  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO DDR Interface
// --------------------------------------------
// The VIFIFO start pointer into DDR memory is a 32-bit number
// The Start pointer will automatically be truncated to land on
// an 8-byte boundary.  That is, bits [2:0] = 0;
#define VDEC2_VLD_MEM_VIFIFO_START_PTR             ((0x1640  << 2) + 0xfe320000)
// The current pointer points so some location between the START and END
// pointers.  The current pointer is a BYTE pointer.  That is, you can
// point to any BYTE address within the START/END range
#define VDEC2_VLD_MEM_VIFIFO_CURR_PTR              ((0x1641  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_VIFIFO_END_PTR               ((0x1642  << 2) + 0xfe320000)
// bit[31]    viff_halt_int_en
// bit[30]    viff_halt_read_enable
// bit[29:26] reserved
// bit[25:16] viff_halt_int_bytes
// bit[15:10] reserved
// bit[9:0]   bytes_available
#define VDEC2_VLD_MEM_VIFIFO_BYTES_AVAIL           ((0x1643  << 2) + 0xfe320000)
// VIFIFO FIFO Control
// bit  [31:24] viff_empty_int_enable_cpu[7:0]
// bit  [23:16] viff_empty_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER < 0x400 Bytes
//   -bit 22 Video BUFFER < 0x200 Bytes
//   -bit 21 Video BUFFER < 0x100 Bytes
//   -bit 20 Video BUFFER < 0x80 Bytes
//   -bit 19 Video BUFFER < 0x40 Bytes
//   -bit 18 Video BUFFER < 0x20 Bytes
//   -bit 17 vififo  < 16 double words
//   -bit 16 vififo  < 8 double words
// bit  [15:13] unused
// bit  [12]    A_urgent
// bit  [11]    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request
// bit  [10]    use_level       Set this bit to 1 to enable filling of the FIFO controlled by the buffer
//                              level control.  If this bit is 0, then use bit[1] to control the enabling of filling
// bit  [9]     Data Ready.     This bit is set when data can be popped
// bit  [8]     fill busy       This bit will be high when we're fetching data from the DDR memory
//                              To reset this module, set cntl_enable = 0, and then wait for busy = 0.
//                              After that you can pulse cntl_init to start over
// bit  [7]     init_with_cntl_init
// bit  [6]     reserved
// bits [5:3]   endian:         see $lib/rtl/ddr_endian.v
// bit  [2]     cntl_empty_en   Set to 1 to enable reading the DDR memory FIFO
//                              Set cntl_empty_en = cntl_fill_en = 0 when pulsing cntl_init
// bit  [1]     cntl_fill_en    Set to 1 to enable reading data from DDR memory
// bit  [0]     cntl_init:      After setting the read pointers, sizes, channel masks
//                              and read masks, set this bit to 1 and then to 0
//                              NOTE:  You don't need to pulse cntl_init if only the start address is
//                              being changed
#define VDEC2_VLD_MEM_VIFIFO_CONTROL               ((0x1644  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO Buffer Level Manager
// --------------------------------------------
#define VDEC2_VLD_MEM_VIFIFO_WP                    ((0x1645  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_VIFIFO_RP                    ((0x1646  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_VIFIFO_LEVEL                 ((0x1647  << 2) + 0xfe320000)
//
// bit  [8]     use_parser_video2_wp
// bit  [7]     vbuf2_out_manual
// bit  [6]     vbuf_out_manual
// bit  [5]     empty (ReadOnly)
// bit  [4]     full (ReadOnly)
// bit  [3:2]   reserved
// bit  [1]     manual mode     Set to 1 for manual write pointer mode
// bit  [0]     Init            Set high then low after everything has been initialized
#define VDEC2_VLD_MEM_VIFIFO_BUF_CNTL              ((0x1648  << 2) + 0xfe320000)
// bit 31:16 -- drop_bytes
// bit 15:14 -- drop_status (Read-Only)
// bit 13:12 -- sync_match_position (Read-Only)
// bit 11:6 -- reserved
// bit 5:4 -- TIME_STAMP_NUMBER, 0-32bits, 1-64bits, 2-96bits, 3-128bits
// bit 3 -- stamp_soft_reset
// bit 2 -- TIME_STAMP_length_enable
// bit 1 -- TIME_STAMP_sync64_enable
// bit 0 -- TIME_STAMP_enable
#define VDEC2_VLD_TIME_STAMP_CNTL                  ((0x1649  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_0
#define VDEC2_VLD_TIME_STAMP_SYNC_0                ((0x164a  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_1
#define VDEC2_VLD_TIME_STAMP_SYNC_1                ((0x164b  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_0
#define VDEC2_VLD_TIME_STAMP_0                     ((0x164c  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_1
#define VDEC2_VLD_TIME_STAMP_1                     ((0x164d  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_2
#define VDEC2_VLD_TIME_STAMP_2                     ((0x164e  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_3
#define VDEC2_VLD_TIME_STAMP_3                     ((0x164f  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_LENGTH
#define VDEC2_VLD_TIME_STAMP_LENGTH                ((0x1650  << 2) + 0xfe320000)
// bit 15:0 vififo_rd_count
#define VDEC2_VLD_MEM_VIFIFO_WRAP_COUNT            ((0x1651  << 2) + 0xfe320000)
// bit 29:24 A_brst_num
// bit 21:16 A_id
// bit 15:0 level_hold
#define VDEC2_VLD_MEM_VIFIFO_MEM_CTL               ((0x1652  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_VBUF_RD_PTR                  ((0x1653  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_VBUF2_RD_PTR                 ((0x1654  << 2) + 0xfe320000)
#define VDEC2_VLD_MEM_SWAP_ADDR                    ((0x1655  << 2) + 0xfe320000)
// bit[23:16] - swap_d_count (Read Only)
// bit[15:8]  - swap_a_count (Read Only)
// bit [7] - swap busy (Read Only)
// bit [6:2] - reserved
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - swap active
#define VDEC2_VLD_MEM_SWAP_CTL                     ((0x1656  << 2) + 0xfe320000)
// bit[12]  -- zero_use_cbp_blk
// bit[11]  -- mv_use_abs (only calculate abs)
// bit[10]  -- mv_use_simple_mode (every size count has same weight)
// bit[9]   -- use_simple_mode (every size count has same weight)
// bit[8]   -- reseet_all_count // write only
// bit[7:5] Reserved
// bit[4:0] pic_quality_rd_idx
#define VDEC2_VDEC_PIC_QUALITY_CTRL                ((0x1657  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- blk88_y_count // 4k will use 20 bits
//   1  -- qp_y_sum // 4k use 27 bits
//   2  -- intra_y_oount // 4k use 20 bits
//   3  -- skipped_y_count // 4k use 20 bits
//   4  -- coeff_non_zero_y_count // 4k use 20 bits
//   5  -- blk66_c_count // 4k will use 20 bits
//   6  -- qp_c_sum // 4k use 26 bits
//   7  -- intra_c_oount // 4k use 20 bits
//   8  -- skipped_cu_c_count // 4k use 20 bits
//   9  -- coeff_non_zero_c_count // 4k use 20 bits
//  10  -- { 1'h0, qp_c_max[6:0], 1'h0, qp_c_min[6:0], 1'h0, qp_y_max[6:0], 1'h0, qp_y_min[6:0]}
//  11  -- blk22_mv_count
//  12  -- {mvy_L1_count[39:32], mvx_L1_count[39:32], mvy_L0_count[39:32], mvx_L0_count[39:32]}
//  13  -- mvx_L0_count[31:0]
//  14  -- mvy_L0_count[31:0]
//  15  -- mvx_L1_count[31:0]
//  16  -- mvy_L1_count[31:0]
//  17  -- {mvx_L0_max, mvx_L0_min} // format : {sign, abs[14:0]}
//  18  -- {mvy_L0_max, mvy_L0_min}
//  19  -- {mvx_L1_max, mvx_L1_min}
//  20  -- {mvy_L1_max, mvy_L1_min}
#define VDEC2_VDEC_PIC_QUALITY_DATA                ((0x1658  << 2) + 0xfe320000)
// 31:0 vdec_stream_crc
#define VDEC2_VDEC_STREAM_CRC                      ((0x1659  << 2) + 0xfe320000)
// 31:0  h264_buff_start_addr
#define VDEC2_VDEC_H264_TOP_BUFF_START             ((0x165a  << 2) + 0xfe320000)
// 31:24 top_read_hole ( *16 bytes)
// 23    h264_top_urgent
// 22    read_has_priority
// 21    read_wait_wrrsp (For tiny frame size)
// 20:18 reserved
// 17    h264_top_mode    // 0:16bytes, 1:32bytes
// 16    h264_hw_top_enable
// 15:0  h264_buff_size
#define VDEC2_VDEC_H264_TOP_CFG                    ((0x165b  << 2) + 0xfe320000)
// 31:16 h264_top_rd_offset
// 15:0  h264_top_wr_offset
#define VDEC2_VDEC_H264_TOP_OFFSET                 ((0x165c  << 2) + 0xfe320000)
// 31:24 h264_top_wrrsp
// 23:16 top_pop_mb_count
// 15:7  reserved
// 6     h264_top_load_pending_2   (ReadOnly)
// 5     h264_top_load_pending_1   (ReadOnly)
// 4     h264_top_store_pending   (ReadOnly)
// 3     need_write   (ReadOnly)
// 2     need_read    (ReadOnly)
// 1     A_write      (ReadOnly)
// 0     A_req (busy) (ReadOnly)
#define VDEC2_VDEC_H264_TOP_CTRL                   ((0x165d  << 2) + 0xfe320000)
// crc check
#define VDEC2_VDEC_VLD_CRC_CTL                     ((0x1660  << 2) + 0xfe320000)
#define VDEC2_VDEC_VLD_CRC_SEED                    ((0x1661  << 2) + 0xfe320000)
#define VDEC2_VDEC_VLD_CRC                         ((0x1662  << 2) + 0xfe320000)
//
// Closing file:  vld_regs.h
//
//
// Reading file:  vld_regs.h
//
//========================================================================
//  VLD module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VLD_CBUS_BASE = 0x16
// -----------------------------------------------
#define HEVC_VLD_STATUS_CTRL                       ((0x3600  << 2) + 0xfe320000)
//
// bit 15 -- use_separate_c_path
// bit 14 -- reserved
// bit 13 -- h264_co_mb_wr_busy
// bit 12 -- vld_error_protect
// bit 11 -- m4_mv_qpixel
// bit 10 -- use_old_shift_en
// bit 9 -- output_mv_not_pmv
// bit 8:5 -- force_zigzag
// bit 4 -- force_zigzag_en
// bit 3 -- disable_viff_anempty_int
// bit 2 -- disable_m2_ac_coeff_one_cycle
// bit 1 -- forced_reset  force reset pmv
// bit 0 -- mpeg_type  0:mpeg1 1: mpeg2
#define HEVC_MPEG1_2_REG                           ((0x3601  << 2) + 0xfe320000)
#define HEVC_F_CODE_REG                            ((0x3602  << 2) + 0xfe320000)
#define HEVC_PIC_HEAD_INFO                         ((0x3603  << 2) + 0xfe320000)
#define HEVC_SLICE_VER_POS_PIC_TYPE                ((0x3604  << 2) + 0xfe320000)
#define HEVC_QP_VALUE_REG                          ((0x3605  << 2) + 0xfe320000)
#define HEVC_MBA_INC                               ((0x3606  << 2) + 0xfe320000)
#define HEVC_MB_MOTION_MODE                        ((0x3607  << 2) + 0xfe320000)
//`define PACKET_BYTE_COUNT   8'h08
// bit 15 -- force_search_startcode_en
// bit 14 -- int_cpu_when_error (before do anything)
// bit 13 -- vld_error_reset
// bit 12 -- return_on_slice_header
// bit 6 -- jpeg_ff00_en
// bit 5:0 -- vld_power_ctl
#define HEVC_POWER_CTL_VLD                         ((0x3608  << 2) + 0xfe320000)
#define HEVC_MB_WIDTH                              ((0x3609  << 2) + 0xfe320000)
#define HEVC_SLICE_QP                              ((0x360a  << 2) + 0xfe320000)
// `define MB_X_MB_Y           8'h0b   /* current MBX and MBY                  */
#define HEVC_PRE_START_CODE                        ((0x360b  << 2) + 0xfe320000)
#define HEVC_SLICE_START_BYTE_01                   ((0x360c  << 2) + 0xfe320000)
#define HEVC_SLICE_START_BYTE_23                   ((0x360d  << 2) + 0xfe320000)
#define HEVC_RESYNC_MARKER_LENGTH                  ((0x360e  << 2) + 0xfe320000)
// bit[6:5] - frame/field info, 01 - top, 10 - bottom, 11 - frame
// bit[4:0] - buffer ID
// L0_BUFF_ID_0, L0_BUFF_ID_1, L1_BUFF_ID_0, L1_BUFF_ID_1
#define HEVC_DECODER_BUFFER_INFO                   ((0x360f  << 2) + 0xfe320000)
#define HEVC_FST_FOR_MV_X                          ((0x3610  << 2) + 0xfe320000)
#define HEVC_FST_FOR_MV_Y                          ((0x3611  << 2) + 0xfe320000)
#define HEVC_SCD_FOR_MV_X                          ((0x3612  << 2) + 0xfe320000)
#define HEVC_SCD_FOR_MV_Y                          ((0x3613  << 2) + 0xfe320000)
#define HEVC_FST_BAK_MV_X                          ((0x3614  << 2) + 0xfe320000)
#define HEVC_FST_BAK_MV_Y                          ((0x3615  << 2) + 0xfe320000)
#define HEVC_SCD_BAK_MV_X                          ((0x3616  << 2) + 0xfe320000)
#define HEVC_SCD_BAK_MV_Y                          ((0x3617  << 2) + 0xfe320000)
// Bit 31 -- h264_non_intra_set_IntraType_need (READ Only)
// Bit[30:27] -- Reserved
// Bit 27 -- disable_one_cycle_vld_data_finished_fix
// Bit 26 -- int_wait_non_intra_set_finish
// Bit 25 -- IntraTypeLeft_use_vcw2f
// Bit 24 -- spatial_scale_no_update_when_f_invalid
// Bit 23 -- spatial_scale_no_update_when_f_zero
// Bit 22 -- pure_jpeg_hw_en
// Bit 21 -- auto_read_AC_COEFF
// Bit 20 -- fast_jpeg_hw_en
// Bit 19 -- vld_swap_reset
// Bit 18 -- set_vld_state
// Bit 17:12 -- set_vld_state_data
// Bit 11 -- set_stcode_state
// Bit 10:9 -- set_stcode_state_data
// Bit 8 -- decoder_parameter_reset
// Bit 7:4 -- read_buffer_interlace  0-progressive, 1-interlace, used in VC1
// bit 3 -- disable_new_stcode_search_fix // From GXM
// bit 2 -- weighting_prediction
// bit 1 -- mb_weighting_flag
// bit 0 -- slice_weighting_flag
#define HEVC_VLD_DECODE_CONTROL                    ((0x3618  << 2) + 0xfe320000)
// bit[15:0] - vld_jpeg_tab_addr
#define HEVC_VLD_JPEG_TAB_ADDR                     ((0x3619  << 2) + 0xfe320000)
#define HEVC_VIFF_BIT_CNT                          ((0x361a  << 2) + 0xfe320000)
#define HEVC_BYTE_ALIGN_PEAK_HI                    ((0x361b  << 2) + 0xfe320000)
#define HEVC_BYTE_ALIGN_PEAK_LO                    ((0x361c  << 2) + 0xfe320000)
#define HEVC_NEXT_ALIGN_PEAK                       ((0x361d  << 2) + 0xfe320000)
// bit 31    : byte_aligned_zero_23_from_org // From GXM
// bit 30    : force_shift_out_drop_flag_zero // From GXM
// bit 29    : en_st_protect_from_org // From GXM
// bit 28    : enable_halt_decode_start_voff
// bit 27    : disable_C_pred_check
// bit 26    : disable_I4_pred_check
// bit 25    : disable_I16_pred_check
// bit 24    : check_avs_1st_drop
// bit 23    : enable_cabac_protect // From GXM
// bit 22    : enable_avs_drop_more
// bit 21    : reset_avs_drop_ptr
// bit 20    : reset_cabac_use_next_at_end_req
// bit 19    : vc1_inv_intra_co_mb_ref_rd
// bit 18    : vc1_inv_co_mb_ref_rd
// bit 17    : vc1_inv_intra_co_mb_ref_wr
// bit 16    : vc1_inv_co_mb_ref_wr
// bit 15    : disable_mv_cal_begin_only
// bit 14    : avs_drop_enable
// bit 13:12 : avs_drop_ptr
// bit 11:8  : avs_demu_ctl_reg
// bit 7 : avs_enable
// bit 6 : disable_dblk_hcmd
// bit 5 : disable_mc_hcmd
// bit 4 : first_mode3_set enable
// bit 3 : first_mode3
// bit 2:1 : vc1_profile  0-SP, 1-MP, 2-reserved, 3-AP
// bit 0   : vc1_enable
#define HEVC_VC1_CONTROL_REG                       ((0x361e  << 2) + 0xfe320000)
#define HEVC_PMV1_X                                ((0x3620  << 2) + 0xfe320000)
#define HEVC_PMV1_Y                                ((0x3621  << 2) + 0xfe320000)
#define HEVC_PMV2_X                                ((0x3622  << 2) + 0xfe320000)
#define HEVC_PMV2_Y                                ((0x3623  << 2) + 0xfe320000)
#define HEVC_PMV3_X                                ((0x3624  << 2) + 0xfe320000)
#define HEVC_PMV3_Y                                ((0x3625  << 2) + 0xfe320000)
#define HEVC_PMV4_X                                ((0x3626  << 2) + 0xfe320000)
#define HEVC_PMV4_Y                                ((0x3627  << 2) + 0xfe320000)
// Can't use the same address for different defines
// Therefore, create a single define that covers both
// Only appears to be used in micro-code since the VLD hardware is
// hard coded.
// `define M4_TABLE_SELECT     8'h28  // Does this exist in HW ? Added from register_mp2.h
// `define M4_TABLE_OUTPUT     8'h28  // Does this exist in HW ? Added from register_mp2.h
#define HEVC_M4_TABLE_SELECT                       ((0x3628  << 2) + 0xfe320000)
#define HEVC_M4_CONTROL_REG                        ((0x3629  << 2) + 0xfe320000)
#define HEVC_BLOCK_NUM                             ((0x362a  << 2) + 0xfe320000)
#define HEVC_PATTERN_CODE                          ((0x362b  << 2) + 0xfe320000)
#define HEVC_MB_INFO                               ((0x362c  << 2) + 0xfe320000)
#define HEVC_VLD_DC_PRED                           ((0x362d  << 2) + 0xfe320000)
#define HEVC_VLD_ERROR_MASK                        ((0x362e  << 2) + 0xfe320000)
#define HEVC_VLD_DC_PRED_C                         ((0x362f  << 2) + 0xfe320000)
#define HEVC_LAST_SLICE_MV_ADDR                    ((0x3630  << 2) + 0xfe320000)
#define HEVC_LAST_MVX                              ((0x3631  << 2) + 0xfe320000)
#define HEVC_LAST_MVY                              ((0x3632  << 2) + 0xfe320000)
#define HEVC_VLD_C38                               ((0x3638  << 2) + 0xfe320000)
#define HEVC_VLD_C39                               ((0x3639  << 2) + 0xfe320000)
#define HEVC_VLD_STATUS                            ((0x363a  << 2) + 0xfe320000)
#define HEVC_VLD_SHIFT_STATUS                      ((0x363b  << 2) + 0xfe320000)
// `define VLD_SHIFT_INFO      8'h3b  // Does this exist in HW ? used in $ucode/mpeg4
#define HEVC_VOFF_STATUS                           ((0x363c  << 2) + 0xfe320000)
#define HEVC_VLD_C3D                               ((0x363d  << 2) + 0xfe320000)
#define HEVC_VLD_DBG_INDEX                         ((0x363e  << 2) + 0xfe320000)
// vld_buff_info -- (index == 0)
// Bit11]    halt_decode_start_voff
// Bit10]    C_pred_error
// Bit[9]    I4_pred_error
// Bit[8]    I16_pred_error
// Bit[7:6]  mv_UR_ready_cnt;
// Bit[5]  vld_wr_idx
// Bit[4]  iq_rd_idx
// Bit[3]  vld_vi_block_rdy_1
// Bit[2]  vld_vi_block_rdy_2
// Bit[1]  voff_empty_1
// Bit[0]  voff_empty_2
// cabac_buff_info_0 -- (index == 1)
// Bit[31] shift_data_ready
// Bit[30:29] Reserved
// Bit[28:24] cabac_buffer_ptr
// Bit[23:0] cabac_buffer
// cabac_buff_info_1 -- (index == 2)
// Bit[31:29] Reserved
// Bit[28:20] Drange
// Bit[19:16] bin_count_4
// Bit[15:13] Reserved
// Bit[12:6] context_mem_do
// Bit[5:3] coeff_state
// Bit[2:0] mvd_state
// h264_mv_present -- (index == 3)
// Bit[31:16] mv_present_l0
// Bit[15:0] mv_present_l1
// h264_mv_cal_info_0 -- (index == 4)
// [31:28] mv_cal_state
// [27:24] direct_spatial_cnt
// Bit[23:21] Reserved
// Bit[20] mv_UR_ready_for_mv_cal
// Bit[19] co_mb_mem_ready_for_mv_cal
// Bit[18] mc_dblk_cmd_if_busy
// Bit[17] h264_co_mb_wr_busy
// Bit[16] H264_cbp_blk_ready
// Bit[15] mc_hcmd_rrdy
// Bit[14] mc_hcmd_srdy
// Bit[13] mc_cmd_if_ready
// Bit[12] mc_hcmd_mv_available
// Bit[11:8] mc_cmd_if_state
// Bit[7] dblk_hcmd_rrdy
// Bit[6] dblk_hcmd_srdy
// Bit[5] dblk_cmd_if_ready
// Bit[4] dblk_hcmd_mv_available
// Bit[3:0] dblk_cmd_if_state
// h264_mv_cal_info_1 -- (index == 5)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l0
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l0
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l0
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l0
// h264_mv_cal_info_2 -- (index == 6)
//  Bit[31:29] Reserved
//  Bit[28:24] total_mvd_num_l1
//  Bit[23:21] Reserved
//  Bit[20:16] mv_cal_ptr_l1
//  Bit[15:13] Reserved
//  Bit[12:8] mc_hcmd_ptr_l1
//  Bit[7:5] Reserved
//  Bit[4:0] dblk_hcmd_ptr_l1
// h264_co_mb_info -- (index == 7)
// Bit[31:26] Reserved
// Bit[25] mv_scale_cal_busy
// Bit[24:20] co_mv_count
// Bit[19:16] co_mv_process_state
// Bit[15] h264_co_mb_rd_busy
// Bit[15] h264_co_mb_rd_ready
// Bit[13:12] co_mv_transfer_block_cnt
// Bit[11:8] co_mv_transfer_ptr
// Bit[7] co_mv_POC_l1_busy
// Bit[6] h264_weight_scale_cal_en
// Bit[5] weight_cal_busy
// Bit[4] weight_cal_not_finished
// Bit[3:0] weight_process_state
#define HEVC_VLD_DBG_DATA                          ((0x363f  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO DDR Interface
// --------------------------------------------
// The VIFIFO start pointer into DDR memory is a 32-bit number
// The Start pointer will automatically be truncated to land on
// an 8-byte boundary.  That is, bits [2:0] = 0;
#define HEVC_VLD_MEM_VIFIFO_START_PTR              ((0x3640  << 2) + 0xfe320000)
// The current pointer points so some location between the START and END
// pointers.  The current pointer is a BYTE pointer.  That is, you can
// point to any BYTE address within the START/END range
#define HEVC_VLD_MEM_VIFIFO_CURR_PTR               ((0x3641  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_VIFIFO_END_PTR                ((0x3642  << 2) + 0xfe320000)
// bit[31]    viff_halt_int_en
// bit[30]    viff_halt_read_enable
// bit[29:26] reserved
// bit[25:16] viff_halt_int_bytes
// bit[15:10] reserved
// bit[9:0]   bytes_available
#define HEVC_VLD_MEM_VIFIFO_BYTES_AVAIL            ((0x3643  << 2) + 0xfe320000)
// VIFIFO FIFO Control
// bit  [31:24] viff_empty_int_enable_cpu[7:0]
// bit  [23:16] viff_empty_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER < 0x400 Bytes
//   -bit 22 Video BUFFER < 0x200 Bytes
//   -bit 21 Video BUFFER < 0x100 Bytes
//   -bit 20 Video BUFFER < 0x80 Bytes
//   -bit 19 Video BUFFER < 0x40 Bytes
//   -bit 18 Video BUFFER < 0x20 Bytes
//   -bit 17 vififo  < 16 double words
//   -bit 16 vififo  < 8 double words
// bit  [15:13] unused
// bit  [12]    A_urgent
// bit  [11]    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request
// bit  [10]    use_level       Set this bit to 1 to enable filling of the FIFO controlled by the buffer
//                              level control.  If this bit is 0, then use bit[1] to control the enabling of filling
// bit  [9]     Data Ready.     This bit is set when data can be popped
// bit  [8]     fill busy       This bit will be high when we're fetching data from the DDR memory
//                              To reset this module, set cntl_enable = 0, and then wait for busy = 0.
//                              After that you can pulse cntl_init to start over
// bit  [7]     init_with_cntl_init
// bit  [6]     reserved
// bits [5:3]   endian:         see $lib/rtl/ddr_endian.v
// bit  [2]     cntl_empty_en   Set to 1 to enable reading the DDR memory FIFO
//                              Set cntl_empty_en = cntl_fill_en = 0 when pulsing cntl_init
// bit  [1]     cntl_fill_en    Set to 1 to enable reading data from DDR memory
// bit  [0]     cntl_init:      After setting the read pointers, sizes, channel masks
//                              and read masks, set this bit to 1 and then to 0
//                              NOTE:  You don't need to pulse cntl_init if only the start address is
//                              being changed
#define HEVC_VLD_MEM_VIFIFO_CONTROL                ((0x3644  << 2) + 0xfe320000)
// --------------------------------------------
// VIFIFO Buffer Level Manager
// --------------------------------------------
#define HEVC_VLD_MEM_VIFIFO_WP                     ((0x3645  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_VIFIFO_RP                     ((0x3646  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_VIFIFO_LEVEL                  ((0x3647  << 2) + 0xfe320000)
//
// bit  [8]     use_parser_video2_wp
// bit  [7]     vbuf2_out_manual
// bit  [6]     vbuf_out_manual
// bit  [5]     empty (ReadOnly)
// bit  [4]     full (ReadOnly)
// bit  [3:2]   reserved
// bit  [1]     manual mode     Set to 1 for manual write pointer mode
// bit  [0]     Init            Set high then low after everything has been initialized
#define HEVC_VLD_MEM_VIFIFO_BUF_CNTL               ((0x3648  << 2) + 0xfe320000)
// bit 31:16 -- drop_bytes
// bit 15:14 -- drop_status (Read-Only)
// bit 13:12 -- sync_match_position (Read-Only)
// bit 11:6 -- reserved
// bit 5:4 -- TIME_STAMP_NUMBER, 0-32bits, 1-64bits, 2-96bits, 3-128bits
// bit 3 -- stamp_soft_reset
// bit 2 -- TIME_STAMP_length_enable
// bit 1 -- TIME_STAMP_sync64_enable
// bit 0 -- TIME_STAMP_enable
#define HEVC_VLD_TIME_STAMP_CNTL                   ((0x3649  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_0
#define HEVC_VLD_TIME_STAMP_SYNC_0                 ((0x364a  << 2) + 0xfe320000)
// bit 31:0 -- TIME_STAMP_SYNC_CODE_1
#define HEVC_VLD_TIME_STAMP_SYNC_1                 ((0x364b  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_0
#define HEVC_VLD_TIME_STAMP_0                      ((0x364c  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_1
#define HEVC_VLD_TIME_STAMP_1                      ((0x364d  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_2
#define HEVC_VLD_TIME_STAMP_2                      ((0x364e  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_3
#define HEVC_VLD_TIME_STAMP_3                      ((0x364f  << 2) + 0xfe320000)
// bit 31:0 TIME_STAMP_LENGTH
#define HEVC_VLD_TIME_STAMP_LENGTH                 ((0x3650  << 2) + 0xfe320000)
// bit 15:0 vififo_rd_count
#define HEVC_VLD_MEM_VIFIFO_WRAP_COUNT             ((0x3651  << 2) + 0xfe320000)
// bit 29:24 A_brst_num
// bit 21:16 A_id
// bit 15:0 level_hold
#define HEVC_VLD_MEM_VIFIFO_MEM_CTL                ((0x3652  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_VBUF_RD_PTR                   ((0x3653  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_VBUF2_RD_PTR                  ((0x3654  << 2) + 0xfe320000)
#define HEVC_VLD_MEM_SWAP_ADDR                     ((0x3655  << 2) + 0xfe320000)
// bit[23:16] - swap_d_count (Read Only)
// bit[15:8]  - swap_a_count (Read Only)
// bit [7] - swap busy (Read Only)
// bit [6:2] - reserved
// bit [1] - 1 - STORE to Memory, 0 - LOAD from Memory
// bit [0] - swap active
#define HEVC_VLD_MEM_SWAP_CTL                      ((0x3656  << 2) + 0xfe320000)
// bit[12]  -- zero_use_cbp_blk
// bit[11]  -- mv_use_abs (only calculate abs)
// bit[10]  -- mv_use_simple_mode (every size count has same weight)
// bit[9]   -- use_simple_mode (every size count has same weight)
// bit[8]   -- reseet_all_count // write only
// bit[7:5] Reserved
// bit[4:0] pic_quality_rd_idx
#define HEVC_VDEC_PIC_QUALITY_CTRL                 ((0x3657  << 2) + 0xfe320000)
// idx  -- read out
//   0  -- blk88_y_count // 4k will use 20 bits
//   1  -- qp_y_sum // 4k use 27 bits
//   2  -- intra_y_oount // 4k use 20 bits
//   3  -- skipped_y_count // 4k use 20 bits
//   4  -- coeff_non_zero_y_count // 4k use 20 bits
//   5  -- blk66_c_count // 4k will use 20 bits
//   6  -- qp_c_sum // 4k use 26 bits
//   7  -- intra_c_oount // 4k use 20 bits
//   8  -- skipped_cu_c_count // 4k use 20 bits
//   9  -- coeff_non_zero_c_count // 4k use 20 bits
//  10  -- { 1'h0, qp_c_max[6:0], 1'h0, qp_c_min[6:0], 1'h0, qp_y_max[6:0], 1'h0, qp_y_min[6:0]}
//  11  -- blk22_mv_count
//  12  -- {mvy_L1_count[39:32], mvx_L1_count[39:32], mvy_L0_count[39:32], mvx_L0_count[39:32]}
//  13  -- mvx_L0_count[31:0]
//  14  -- mvy_L0_count[31:0]
//  15  -- mvx_L1_count[31:0]
//  16  -- mvy_L1_count[31:0]
//  17  -- {mvx_L0_max, mvx_L0_min} // format : {sign, abs[14:0]}
//  18  -- {mvy_L0_max, mvy_L0_min}
//  19  -- {mvx_L1_max, mvx_L1_min}
//  20  -- {mvy_L1_max, mvy_L1_min}
#define HEVC_VDEC_PIC_QUALITY_DATA                 ((0x3658  << 2) + 0xfe320000)
// 31:0 vdec_stream_crc
#define HEVC_VDEC_STREAM_CRC                       ((0x3659  << 2) + 0xfe320000)
// 31:0  h264_buff_start_addr
#define HEVC_VDEC_H264_TOP_BUFF_START              ((0x365a  << 2) + 0xfe320000)
// 31:24 top_read_hole ( *16 bytes)
// 23    h264_top_urgent
// 22    read_has_priority
// 21    read_wait_wrrsp (For tiny frame size)
// 20:18 reserved
// 17    h264_top_mode    // 0:16bytes, 1:32bytes
// 16    h264_hw_top_enable
// 15:0  h264_buff_size
#define HEVC_VDEC_H264_TOP_CFG                     ((0x365b  << 2) + 0xfe320000)
// 31:16 h264_top_rd_offset
// 15:0  h264_top_wr_offset
#define HEVC_VDEC_H264_TOP_OFFSET                  ((0x365c  << 2) + 0xfe320000)
// 31:24 h264_top_wrrsp
// 23:16 top_pop_mb_count
// 15:7  reserved
// 6     h264_top_load_pending_2   (ReadOnly)
// 5     h264_top_load_pending_1   (ReadOnly)
// 4     h264_top_store_pending   (ReadOnly)
// 3     need_write   (ReadOnly)
// 2     need_read    (ReadOnly)
// 1     A_write      (ReadOnly)
// 0     A_req (busy) (ReadOnly)
#define HEVC_VDEC_H264_TOP_CTRL                    ((0x365d  << 2) + 0xfe320000)
// crc check
#define HEVC_VDEC_VLD_CRC_CTL                      ((0x3660  << 2) + 0xfe320000)
#define HEVC_VDEC_VLD_CRC_SEED                     ((0x3661  << 2) + 0xfe320000)
#define HEVC_VDEC_VLD_CRC                          ((0x3662  << 2) + 0xfe320000)
//
// Closing file:  vld_regs.h
//
//
// Reading file:  iqidct_regs.h
//
//========================================================================
//  IQ/IDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_IQIDCT_CBUS_BASE = 0x17
// -----------------------------------------------
#define HCODEC_VCOP_CTRL_REG                       ((0x1700  << 2) + 0xfe320000)
#define HCODEC_QP_CTRL_REG                         ((0x1701  << 2) + 0xfe320000)
#define HCODEC_INTRA_QUANT_MATRIX                  ((0x1702  << 2) + 0xfe320000)
#define HCODEC_NON_I_QUANT_MATRIX                  ((0x1703  << 2) + 0xfe320000)
#define HCODEC_DC_SCALER                           ((0x1704  << 2) + 0xfe320000)
#define HCODEC_DC_AC_CTRL                          ((0x1705  << 2) + 0xfe320000)
// `define RV_AI_CTRL          8'h05  // ONLY for $ucode/real/amrisc/rv.s reg value from apollo
#define HCODEC_DC_AC_SCALE_MUL                     ((0x1706  << 2) + 0xfe320000)
#define HCODEC_DC_AC_SCALE_DIV                     ((0x1707  << 2) + 0xfe320000)
// `define DC_AC_SCALE_RESULT  8'h06
// `define RESERVED_E07        8'h07
#define HCODEC_POWER_CTL_IQIDCT                    ((0x1708  << 2) + 0xfe320000)
#define HCODEC_RV_AI_Y_X                           ((0x1709  << 2) + 0xfe320000)
#define HCODEC_RV_AI_U_X                           ((0x170a  << 2) + 0xfe320000)
#define HCODEC_RV_AI_V_X                           ((0x170b  << 2) + 0xfe320000)
// bit 15:0 will count up when rv_ai_mb finished when non zero
// and rv_ai_mb_finished_int will be generate when this is not zero
#define HCODEC_RV_AI_MB_COUNT                      ((0x170c  << 2) + 0xfe320000)
// For H264 I in PB picture Use -- dma type : h264_next_intra_dma
#define HCODEC_NEXT_INTRA_DMA_ADDRESS              ((0x170d  << 2) + 0xfe320000)
// Bit 18 -- neighbor_intra_dcac_do_not_use_reg
// Bit 17 -- neighbor_intra_idct_use_reg
// Bit 16 -- dcac_dma_read_cache_disable
// Bit 15 -- dcac_dma_urgent
// Bit 14 -- nv21_swap
// Bit 13 -- nv21_top_dma
// Bit 12 -- reset_rv_ai_wait_rd_data
// Bit 11 -- set_rv_ai_wait_rd_data [12:11] = 3 means only dec 1 (For Skipped MB of MBAFF)
// Bit 10 -- rv_ai_wait_rd_data (Read Only)
// Bit 9 -- enable_rv_ai_wait_rd_data
// Bit 8 -- disable_vc1_mv_update
// Bit 7 -- pred_dc_signed
// Bit 6 -- inc_vld_ready_count
// Bit 5 -- dec_vld_ready_count
// Bit 4 -- disable_ref_bidir_fix
// Bit 3 -- disable_MV_UL_l1_bot_fix
// Bit 2 -- disable_mb_aff_fix
// Bit 1 -- canvas_addr_7
// Bit 0 -- constrained_intra_pred_flag for H264
#define HCODEC_IQIDCT_CONTROL                      ((0x170e  << 2) + 0xfe320000)
// Bit[31:19] Reserved
// Bit[18] iq_waiting
// Bit[17] iq_om_wr_idx
// Bit[16] iq_om_rd_idx
// Bit[15] iq_om_busy
// Bit[14] iq_om_2_busy
// Bit[13] idx_fifo_0
// Bit[12] idx_fifo_1
// Bit[11] idx_fifo_2
// Bit[10] idx_fifo_3
// Bit[9] idx_fifo_4
// Bit[8] idx_fifo_5
// Bit[7] idx_fifo_6
// Bit[6] idx_fifo_7
// Bit[5:3] idx_fifo_wp
// Bit[2:0] idx_fifo_rp
#define HCODEC_IQIDCT_DEBUG_INFO_0                 ((0x170f  << 2) + 0xfe320000)
// For RTL Simulation Only
#define HCODEC_DEBLK_CMD                           ((0x1710  << 2) + 0xfe320000)
// Bit[15+16] ds_mc_valid_2
// Bit[14+16] new_idct1_rd_idx_2
// Bit[13+16] new_idct1_wr_idx_2
// Bit[12+16] idct1_buff0_busy_2
// Bit[11+16] idct1_buff1_busy_2
// Bit[10+16] new_idct1_busy_2
// Bit[9+16] iq_om_8val_2
// Bit[8+16] idct1_pipe_busy_2
// Bit[7+16] wait_mb_left_finish_hold_2
// Bit[6+16] new_idct2_rd_idx_2
// Bit[5+16] new_idct2_wr_idx_2
// Bit[4+16] idct2_buff0_busy_2
// Bit[3+16] idct2_buff1_busy_2
// Bit[2+16] idct2_en_2
// Bit[1+16] new_idct2_busy_2
// Bit[0+16] new_idct1_ready_2
// Bit[15] ds_mc_valid_1
// Bit[14] new_idct1_rd_idx_1
// Bit[13] new_idct1_wr_idx_1
// Bit[12] idct1_buff0_busy_1
// Bit[11] idct1_buff1_busy_1
// Bit[10] new_idct1_busy_1
// Bit[9] iq_om_8val_1
// Bit[8] idct1_pipe_busy_1
// Bit[7] wait_mb_left_finish_hold_1
// Bit[6] new_idct2_rd_idx_1
// Bit[5] new_idct2_wr_idx_1
// Bit[4] idct2_buff0_busy_1
// Bit[3] idct2_buff1_busy_1
// Bit[2] idct2_en_1
// Bit[1] new_idct2_busy_1
// Bit[0] new_idct1_ready_1
#define HCODEC_IQIDCT_DEBUG_IDCT                   ((0x1711  << 2) + 0xfe320000)
// bit 31 -- convas_enable
// bit 30:24 -- convas_x_count ( 8 pixels / 64 bits )
// bit 23:16 -- convas_y_count
// bit 17 -- I_in_P_prefetch_active
// bit 16 -- force_byte64_bypass
// bit 15   -- dcac_dma_busy
// bit 14   -- dcac_dma_read_cache_active
// bit 13:8 -- dcac_dma_count
// bit 7    -- dcac_dma_rw
// bit 6    -- dcac_skip_read_mode
// bit 5:0  -- dcac_dma_offset
#define HCODEC_DCAC_DMA_CTRL                       ((0x1712  << 2) + 0xfe320000)
// when (convas_enable == 0 )
//   bit 31:0 dcac_dma_addr
// when (convas_enable == 1 )
//   bit 31:25 canvas_addr (7 bits)
//   bit 24:12 convas_y_start ( 13 btis )
//   bit 11:0  convas_x_start ( 12 btis )
#define HCODEC_DCAC_DMA_ADDRESS                    ((0x1713  << 2) + 0xfe320000)
// bit 7:0 -- dcac_cpu_addr
#define HCODEC_DCAC_CPU_ADDRESS                    ((0x1714  << 2) + 0xfe320000)
// bit 31:0 -- dcac_cpu_data
#define HCODEC_DCAC_CPU_DATA                       ((0x1715  << 2) + 0xfe320000)
// bit 31:19 -- reserved
// bit 18:16 -- block_num_reg -- Read-Only
// bit 15:0 -- dcac_mb_count
#define HCODEC_DCAC_MB_COUNT                       ((0x1716  << 2) + 0xfe320000)
// bit 31:19 -- reserved
//   bit 18 -- iq 3fifo bypass en
// For H264 :
//   bit 17:2 -- h264_quant
//   bit 11:6 -- h264_quant_c
//   bit  5:0 -- h264_quant_c
// For VC1 :
//   bit    17 -- qindex_GT_8
//   bit    16 -- HalfQPStep
//   bit 15:12 -- eQuantMode
//   bit 11:6  -- AltPQuant
//   bit  5:0  -- PQuant
//
#define HCODEC_IQ_QUANT                            ((0x1717  << 2) + 0xfe320000)
// bit 31:24  -- bitplane_width
// bit 23:16  -- bitplane_height
// bit 15:14  -- bitplane_start_x
// bit 13:12  -- bitplane_start_y
// bit 11:4   -- reserved
// bit 3:1    -- bitplane_type
// bit 0      -- bitplane_busy
#define HCODEC_VC1_BITPLANE_CTL                    ((0x1718  << 2) + 0xfe320000)
// bit 24:16  -- wq_param1
// bit  8: 0  -- wq_param0
#define HCODEC_AVSP_IQ_WQ_PARAM_01                 ((0x1719  << 2) + 0xfe320000)
// bit 24:16  -- wq_param3
// bit  8: 0  -- wq_param2
#define HCODEC_AVSP_IQ_WQ_PARAM_23                 ((0x171a  << 2) + 0xfe320000)
// bit 24:16  -- wq_param5
// bit  8: 0  -- wq_param4
#define HCODEC_AVSP_IQ_WQ_PARAM_45                 ((0x171b  << 2) + 0xfe320000)
// bit    31  -- weight_quant_en
// bit 17:16  -- current_scene_model
// bit 12: 8  -- chroma_qp_delta_cr
// bit  4: 0  -- chroma_qp_delta_cb
#define HCODEC_AVSP_IQ_CTL                         ((0x171c  << 2) + 0xfe320000)
// bit 30:28 - rd_buf_wr_addr // Read Only
// bit 27    - Reserved
// bit 26:24 - rd_buf_rd_addr // Read Only
// bit 23:20 - rd_data_pending // Read Only
// bit 19:16 - rd_cache_valid_cnt // Read Only
// bit 15    - Reserved
// bit 14:12 - ddr_byte64_rd_status // READ Only
// bit 11    - Reserved
// bit 10:8  - wr_buf_rd_ptr  // Read Only
// bit  7:4  - wr_buf_cnt     // Read Only
// bit  3:2  - rd_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:invalid_cache
// bit  1:0  - wr_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:flush
#define HCODEC_DCAC_DDR_BYTE64_CTL                 ((0x171d  << 2) + 0xfe320000)
#define HCODEC_DCAC_DMA_MIN_ADDR                   ((0x171e  << 2) + 0xfe320000)
#define HCODEC_DCAC_DMA_MAX_ADDR                   ((0x171f  << 2) + 0xfe320000)
// bit[31:28] - RV_AI_BUFF_INC  // 6 for normal 12 for MBAFF
// bit[27] - dcac_dma_hw_enable
// bit[26] - dcac_dma_int_use_state
// bit[18] - I_in_P_prefetch_active_disable
// bit[17] - force_top_intra_mv_bypass_disable
// bit[16] - dcac_dma_limit_enable
// bit[15:12] - max_wrrsp // 0 small size, otherwise use RV_AI_BUFF_INC
// bit[11:8] - max_wr_buf_rd_ptr // 0
// bit[7:4] - max_wr_buf_cnt // 7
// bit[3] dcac_dma_comp_busy_wrrsp_en
// bit[2] dcac_dma_comp_busy_wr_buf_rd_ptr_en
// bit[1] dcac_dma_comp_busy_wr_buf_cnt_en
// bit[0] dcac_dma_comp_busy_dma_busy_en
#define HCODEC_DCAC_DMA_HW_CTL_CFG                 ((0x1720  << 2) + 0xfe320000)
// bit[31] - inc_pic_mb_count
// bit[30] - dec_pic_mb_count
// bit[15:0] i_pic_mb_count (when not inc_pic_mb_count)
#define HCODEC_I_PIC_MB_COUNT_HW                   ((0x1721  << 2) + 0xfe320000)
// bit[9]   dec_mv_cal_ready  // work_with set_mv_cal_ready together
// bit[8]   mb_aff_added_dma
// bit[7]   set_mv_cal_ready  // need to send H264_SET_CLEAR_MV_CAL_READY
// bit[6]   DCAC_PREVIOUS_mb_type_eq_0
// bit[5:4] ai_dma_buffer
// bit[3:2] need_read_top_info
// bit[1:0] read_top_info_state
#define HCODEC_DCAC_DMA_HW_INFO                    ((0x1722  << 2) + 0xfe320000)
// bit[31:16] ai_read_offset
// bit[15:0]  ai_write_offset
#define HCODEC_DCAC_DMA_HW_OFFSET                  ((0x1723  << 2) + 0xfe320000)
// bit[23:16] mb_width
// bit[15:0] RV_AI_BUFF_START
#define HCODEC_DCAC_DMA_HW_BUFF_START              ((0x1724  << 2) + 0xfe320000)
// bit[31:0] NEXT_INTRA_READ_ADDR
#define HCODEC_NEXT_INTRA_READ_ADDR_HW             ((0x1725  << 2) + 0xfe320000)
// bit[31] dcac_dma_comp_busy (Read Only)
// bit[30] ai_read_start_update_enable (Write Only) wr_buf_cnt_busy(Read)
// bit[29] ai_write_start_update_enable(Write Only) wr_buf_rd_ptr_busy(Read)
// bit[28] rv_ai_status_update_enable (Write Only) wrrsp_busy(Read)
// bit[27:16] ai_read_start
// bit[15:4]  ai_write_start
// bit[3:0]   rv_ai_status
#define HCODEC_DCAC_DMA_HW_CTL                     ((0x1726  << 2) + 0xfe320000)
// bit[31:0] mbbot_addr
#define HCODEC_DCAC_DMA_HW_MBBOT_ADDR              ((0x1727  << 2) + 0xfe320000)
// bit[31:16] total_mby
// bit[15:0] DCAC_MBX
#define HCODEC_DCAC_DMA_HW_MBXY                    ((0x1728  << 2) + 0xfe320000)
// bit[27:16] - MBX
// bit[15:0]  - slice_mb_count
#define HCODEC_SET_HW_TLR                          ((0x1729  << 2) + 0xfe320000)
// crc check
#define HCODEC_VDEC_IQIDCT_CRC_CTL                 ((0x172a  << 2) + 0xfe320000)
#define HCODEC_VDEC_IQIDCT_CRC_SEED                ((0x172b  << 2) + 0xfe320000)
#define HCODEC_VDEC_IQIDCT_CRC                     ((0x172c  << 2) + 0xfe320000)
//======================================
//  VCOP Control Register Bits
//
//======================================
    //`define IQIDCT_RESET	    16'h0001	    // Bit 0
//======================================
//  QP Control Register Bits
//
//======================================
// Duplicate Address:  When actually used
// please move to a different address
// `define FLD_DCT_TYPE	    16'h0100	    // Bit 8	0 = Frame DCT; 1 = field DCT
//
// Closing file:  iqidct_regs.h
//
//
// Reading file:  iqidct_regs.h
//
//========================================================================
//  IQ/IDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_IQIDCT_CBUS_BASE = 0x17
// -----------------------------------------------
#define VDEC2_VCOP_CTRL_REG                        ((0x1700  << 2) + 0xfe320000)
#define VDEC2_QP_CTRL_REG                          ((0x1701  << 2) + 0xfe320000)
#define VDEC2_INTRA_QUANT_MATRIX                   ((0x1702  << 2) + 0xfe320000)
#define VDEC2_NON_I_QUANT_MATRIX                   ((0x1703  << 2) + 0xfe320000)
#define VDEC2_DC_SCALER                            ((0x1704  << 2) + 0xfe320000)
#define VDEC2_DC_AC_CTRL                           ((0x1705  << 2) + 0xfe320000)
// `define RV_AI_CTRL          8'h05  // ONLY for $ucode/real/amrisc/rv.s reg value from apollo
#define VDEC2_DC_AC_SCALE_MUL                      ((0x1706  << 2) + 0xfe320000)
#define VDEC2_DC_AC_SCALE_DIV                      ((0x1707  << 2) + 0xfe320000)
// `define DC_AC_SCALE_RESULT  8'h06
// `define RESERVED_E07        8'h07
#define VDEC2_POWER_CTL_IQIDCT                     ((0x1708  << 2) + 0xfe320000)
#define VDEC2_RV_AI_Y_X                            ((0x1709  << 2) + 0xfe320000)
#define VDEC2_RV_AI_U_X                            ((0x170a  << 2) + 0xfe320000)
#define VDEC2_RV_AI_V_X                            ((0x170b  << 2) + 0xfe320000)
// bit 15:0 will count up when rv_ai_mb finished when non zero
// and rv_ai_mb_finished_int will be generate when this is not zero
#define VDEC2_RV_AI_MB_COUNT                       ((0x170c  << 2) + 0xfe320000)
// For H264 I in PB picture Use -- dma type : h264_next_intra_dma
#define VDEC2_NEXT_INTRA_DMA_ADDRESS               ((0x170d  << 2) + 0xfe320000)
// Bit 18 -- neighbor_intra_dcac_do_not_use_reg
// Bit 17 -- neighbor_intra_idct_use_reg
// Bit 16 -- dcac_dma_read_cache_disable
// Bit 15 -- dcac_dma_urgent
// Bit 14 -- nv21_swap
// Bit 13 -- nv21_top_dma
// Bit 12 -- reset_rv_ai_wait_rd_data
// Bit 11 -- set_rv_ai_wait_rd_data [12:11] = 3 means only dec 1 (For Skipped MB of MBAFF)
// Bit 10 -- rv_ai_wait_rd_data (Read Only)
// Bit 9 -- enable_rv_ai_wait_rd_data
// Bit 8 -- disable_vc1_mv_update
// Bit 7 -- pred_dc_signed
// Bit 6 -- inc_vld_ready_count
// Bit 5 -- dec_vld_ready_count
// Bit 4 -- disable_ref_bidir_fix
// Bit 3 -- disable_MV_UL_l1_bot_fix
// Bit 2 -- disable_mb_aff_fix
// Bit 1 -- canvas_addr_7
// Bit 0 -- constrained_intra_pred_flag for H264
#define VDEC2_IQIDCT_CONTROL                       ((0x170e  << 2) + 0xfe320000)
// Bit[31:19] Reserved
// Bit[18] iq_waiting
// Bit[17] iq_om_wr_idx
// Bit[16] iq_om_rd_idx
// Bit[15] iq_om_busy
// Bit[14] iq_om_2_busy
// Bit[13] idx_fifo_0
// Bit[12] idx_fifo_1
// Bit[11] idx_fifo_2
// Bit[10] idx_fifo_3
// Bit[9] idx_fifo_4
// Bit[8] idx_fifo_5
// Bit[7] idx_fifo_6
// Bit[6] idx_fifo_7
// Bit[5:3] idx_fifo_wp
// Bit[2:0] idx_fifo_rp
#define VDEC2_IQIDCT_DEBUG_INFO_0                  ((0x170f  << 2) + 0xfe320000)
// For RTL Simulation Only
#define VDEC2_DEBLK_CMD                            ((0x1710  << 2) + 0xfe320000)
// Bit[15+16] ds_mc_valid_2
// Bit[14+16] new_idct1_rd_idx_2
// Bit[13+16] new_idct1_wr_idx_2
// Bit[12+16] idct1_buff0_busy_2
// Bit[11+16] idct1_buff1_busy_2
// Bit[10+16] new_idct1_busy_2
// Bit[9+16] iq_om_8val_2
// Bit[8+16] idct1_pipe_busy_2
// Bit[7+16] wait_mb_left_finish_hold_2
// Bit[6+16] new_idct2_rd_idx_2
// Bit[5+16] new_idct2_wr_idx_2
// Bit[4+16] idct2_buff0_busy_2
// Bit[3+16] idct2_buff1_busy_2
// Bit[2+16] idct2_en_2
// Bit[1+16] new_idct2_busy_2
// Bit[0+16] new_idct1_ready_2
// Bit[15] ds_mc_valid_1
// Bit[14] new_idct1_rd_idx_1
// Bit[13] new_idct1_wr_idx_1
// Bit[12] idct1_buff0_busy_1
// Bit[11] idct1_buff1_busy_1
// Bit[10] new_idct1_busy_1
// Bit[9] iq_om_8val_1
// Bit[8] idct1_pipe_busy_1
// Bit[7] wait_mb_left_finish_hold_1
// Bit[6] new_idct2_rd_idx_1
// Bit[5] new_idct2_wr_idx_1
// Bit[4] idct2_buff0_busy_1
// Bit[3] idct2_buff1_busy_1
// Bit[2] idct2_en_1
// Bit[1] new_idct2_busy_1
// Bit[0] new_idct1_ready_1
#define VDEC2_IQIDCT_DEBUG_IDCT                    ((0x1711  << 2) + 0xfe320000)
// bit 31 -- convas_enable
// bit 30:24 -- convas_x_count ( 8 pixels / 64 bits )
// bit 23:16 -- convas_y_count
// bit 17 -- I_in_P_prefetch_active
// bit 16 -- force_byte64_bypass
// bit 15   -- dcac_dma_busy
// bit 14   -- dcac_dma_read_cache_active
// bit 13:8 -- dcac_dma_count
// bit 7    -- dcac_dma_rw
// bit 6    -- dcac_skip_read_mode
// bit 5:0  -- dcac_dma_offset
#define VDEC2_DCAC_DMA_CTRL                        ((0x1712  << 2) + 0xfe320000)
// when (convas_enable == 0 )
//   bit 31:0 dcac_dma_addr
// when (convas_enable == 1 )
//   bit 31:25 canvas_addr (7 bits)
//   bit 24:12 convas_y_start ( 13 btis )
//   bit 11:0  convas_x_start ( 12 btis )
#define VDEC2_DCAC_DMA_ADDRESS                     ((0x1713  << 2) + 0xfe320000)
// bit 7:0 -- dcac_cpu_addr
#define VDEC2_DCAC_CPU_ADDRESS                     ((0x1714  << 2) + 0xfe320000)
// bit 31:0 -- dcac_cpu_data
#define VDEC2_DCAC_CPU_DATA                        ((0x1715  << 2) + 0xfe320000)
// bit 31:19 -- reserved
// bit 18:16 -- block_num_reg -- Read-Only
// bit 15:0 -- dcac_mb_count
#define VDEC2_DCAC_MB_COUNT                        ((0x1716  << 2) + 0xfe320000)
// bit 31:19 -- reserved
//   bit 18 -- iq 3fifo bypass en
// For H264 :
//   bit 17:2 -- h264_quant
//   bit 11:6 -- h264_quant_c
//   bit  5:0 -- h264_quant_c
// For VC1 :
//   bit    17 -- qindex_GT_8
//   bit    16 -- HalfQPStep
//   bit 15:12 -- eQuantMode
//   bit 11:6  -- AltPQuant
//   bit  5:0  -- PQuant
//
#define VDEC2_IQ_QUANT                             ((0x1717  << 2) + 0xfe320000)
// bit 31:24  -- bitplane_width
// bit 23:16  -- bitplane_height
// bit 15:14  -- bitplane_start_x
// bit 13:12  -- bitplane_start_y
// bit 11:4   -- reserved
// bit 3:1    -- bitplane_type
// bit 0      -- bitplane_busy
#define VDEC2_VC1_BITPLANE_CTL                     ((0x1718  << 2) + 0xfe320000)
// bit 24:16  -- wq_param1
// bit  8: 0  -- wq_param0
#define VDEC2_AVSP_IQ_WQ_PARAM_01                  ((0x1719  << 2) + 0xfe320000)
// bit 24:16  -- wq_param3
// bit  8: 0  -- wq_param2
#define VDEC2_AVSP_IQ_WQ_PARAM_23                  ((0x171a  << 2) + 0xfe320000)
// bit 24:16  -- wq_param5
// bit  8: 0  -- wq_param4
#define VDEC2_AVSP_IQ_WQ_PARAM_45                  ((0x171b  << 2) + 0xfe320000)
// bit    31  -- weight_quant_en
// bit 17:16  -- current_scene_model
// bit 12: 8  -- chroma_qp_delta_cr
// bit  4: 0  -- chroma_qp_delta_cb
#define VDEC2_AVSP_IQ_CTL                          ((0x171c  << 2) + 0xfe320000)
// bit 30:28 - rd_buf_wr_addr // Read Only
// bit 27    - Reserved
// bit 26:24 - rd_buf_rd_addr // Read Only
// bit 23:20 - rd_data_pending // Read Only
// bit 19:16 - rd_cache_valid_cnt // Read Only
// bit 15    - Reserved
// bit 14:12 - ddr_byte64_rd_status // READ Only
// bit 11    - Reserved
// bit 10:8  - wr_buf_rd_ptr  // Read Only
// bit  7:4  - wr_buf_cnt     // Read Only
// bit  3:2  - rd_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:invalid_cache
// bit  1:0  - wr_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:flush
#define VDEC2_DCAC_DDR_BYTE64_CTL                  ((0x171d  << 2) + 0xfe320000)
#define VDEC2_DCAC_DMA_MIN_ADDR                    ((0x171e  << 2) + 0xfe320000)
#define VDEC2_DCAC_DMA_MAX_ADDR                    ((0x171f  << 2) + 0xfe320000)
// bit[31:28] - RV_AI_BUFF_INC  // 6 for normal 12 for MBAFF
// bit[27] - dcac_dma_hw_enable
// bit[26] - dcac_dma_int_use_state
// bit[18] - I_in_P_prefetch_active_disable
// bit[17] - force_top_intra_mv_bypass_disable
// bit[16] - dcac_dma_limit_enable
// bit[15:12] - max_wrrsp // 0 small size, otherwise use RV_AI_BUFF_INC
// bit[11:8] - max_wr_buf_rd_ptr // 0
// bit[7:4] - max_wr_buf_cnt // 7
// bit[3] dcac_dma_comp_busy_wrrsp_en
// bit[2] dcac_dma_comp_busy_wr_buf_rd_ptr_en
// bit[1] dcac_dma_comp_busy_wr_buf_cnt_en
// bit[0] dcac_dma_comp_busy_dma_busy_en
#define VDEC2_DCAC_DMA_HW_CTL_CFG                  ((0x1720  << 2) + 0xfe320000)
// bit[31] - inc_pic_mb_count
// bit[30] - dec_pic_mb_count
// bit[15:0] i_pic_mb_count (when not inc_pic_mb_count)
#define VDEC2_I_PIC_MB_COUNT_HW                    ((0x1721  << 2) + 0xfe320000)
// bit[9]   dec_mv_cal_ready  // work_with set_mv_cal_ready together
// bit[8]   mb_aff_added_dma
// bit[7]   set_mv_cal_ready  // need to send H264_SET_CLEAR_MV_CAL_READY
// bit[6]   DCAC_PREVIOUS_mb_type_eq_0
// bit[5:4] ai_dma_buffer
// bit[3:2] need_read_top_info
// bit[1:0] read_top_info_state
#define VDEC2_DCAC_DMA_HW_INFO                     ((0x1722  << 2) + 0xfe320000)
// bit[31:16] ai_read_offset
// bit[15:0]  ai_write_offset
#define VDEC2_DCAC_DMA_HW_OFFSET                   ((0x1723  << 2) + 0xfe320000)
// bit[23:16] mb_width
// bit[15:0] RV_AI_BUFF_START
#define VDEC2_DCAC_DMA_HW_BUFF_START               ((0x1724  << 2) + 0xfe320000)
// bit[31:0] NEXT_INTRA_READ_ADDR
#define VDEC2_NEXT_INTRA_READ_ADDR_HW              ((0x1725  << 2) + 0xfe320000)
// bit[31] dcac_dma_comp_busy (Read Only)
// bit[30] ai_read_start_update_enable (Write Only) wr_buf_cnt_busy(Read)
// bit[29] ai_write_start_update_enable(Write Only) wr_buf_rd_ptr_busy(Read)
// bit[28] rv_ai_status_update_enable (Write Only) wrrsp_busy(Read)
// bit[27:16] ai_read_start
// bit[15:4]  ai_write_start
// bit[3:0]   rv_ai_status
#define VDEC2_DCAC_DMA_HW_CTL                      ((0x1726  << 2) + 0xfe320000)
// bit[31:0] mbbot_addr
#define VDEC2_DCAC_DMA_HW_MBBOT_ADDR               ((0x1727  << 2) + 0xfe320000)
// bit[31:16] total_mby
// bit[15:0] DCAC_MBX
#define VDEC2_DCAC_DMA_HW_MBXY                     ((0x1728  << 2) + 0xfe320000)
// bit[27:16] - MBX
// bit[15:0]  - slice_mb_count
#define VDEC2_SET_HW_TLR                           ((0x1729  << 2) + 0xfe320000)
// crc check
#define VDEC2_VDEC_IQIDCT_CRC_CTL                  ((0x172a  << 2) + 0xfe320000)
#define VDEC2_VDEC_IQIDCT_CRC_SEED                 ((0x172b  << 2) + 0xfe320000)
#define VDEC2_VDEC_IQIDCT_CRC                      ((0x172c  << 2) + 0xfe320000)
//======================================
//  VCOP Control Register Bits
//
//======================================
    //`define IQIDCT_RESET	    16'h0001	    // Bit 0
//======================================
//  QP Control Register Bits
//
//======================================
// Duplicate Address:  When actually used
// please move to a different address
// `define FLD_DCT_TYPE	    16'h0100	    // Bit 8	0 = Frame DCT; 1 = field DCT
//
// Closing file:  iqidct_regs.h
//
//
// Reading file:  iqidct_regs.h
//
//========================================================================
//  IQ/IDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_IQIDCT_CBUS_BASE = 0x17
// -----------------------------------------------
#define HEVC_VCOP_CTRL_REG                         ((0x3700  << 2) + 0xfe320000)
#define HEVC_QP_CTRL_REG                           ((0x3701  << 2) + 0xfe320000)
#define HEVC_INTRA_QUANT_MATRIX                    ((0x3702  << 2) + 0xfe320000)
#define HEVC_NON_I_QUANT_MATRIX                    ((0x3703  << 2) + 0xfe320000)
#define HEVC_DC_SCALER                             ((0x3704  << 2) + 0xfe320000)
#define HEVC_DC_AC_CTRL                            ((0x3705  << 2) + 0xfe320000)
// `define RV_AI_CTRL          8'h05  // ONLY for $ucode/real/amrisc/rv.s reg value from apollo
#define HEVC_DC_AC_SCALE_MUL                       ((0x3706  << 2) + 0xfe320000)
#define HEVC_DC_AC_SCALE_DIV                       ((0x3707  << 2) + 0xfe320000)
// `define DC_AC_SCALE_RESULT  8'h06
// `define RESERVED_E07        8'h07
#define HEVC_POWER_CTL_IQIDCT                      ((0x3708  << 2) + 0xfe320000)
#define HEVC_RV_AI_Y_X                             ((0x3709  << 2) + 0xfe320000)
#define HEVC_RV_AI_U_X                             ((0x370a  << 2) + 0xfe320000)
#define HEVC_RV_AI_V_X                             ((0x370b  << 2) + 0xfe320000)
// bit 15:0 will count up when rv_ai_mb finished when non zero
// and rv_ai_mb_finished_int will be generate when this is not zero
#define HEVC_RV_AI_MB_COUNT                        ((0x370c  << 2) + 0xfe320000)
// For H264 I in PB picture Use -- dma type : h264_next_intra_dma
#define HEVC_NEXT_INTRA_DMA_ADDRESS                ((0x370d  << 2) + 0xfe320000)
// Bit 18 -- neighbor_intra_dcac_do_not_use_reg
// Bit 17 -- neighbor_intra_idct_use_reg
// Bit 16 -- dcac_dma_read_cache_disable
// Bit 15 -- dcac_dma_urgent
// Bit 14 -- nv21_swap
// Bit 13 -- nv21_top_dma
// Bit 12 -- reset_rv_ai_wait_rd_data
// Bit 11 -- set_rv_ai_wait_rd_data [12:11] = 3 means only dec 1 (For Skipped MB of MBAFF)
// Bit 10 -- rv_ai_wait_rd_data (Read Only)
// Bit 9 -- enable_rv_ai_wait_rd_data
// Bit 8 -- disable_vc1_mv_update
// Bit 7 -- pred_dc_signed
// Bit 6 -- inc_vld_ready_count
// Bit 5 -- dec_vld_ready_count
// Bit 4 -- disable_ref_bidir_fix
// Bit 3 -- disable_MV_UL_l1_bot_fix
// Bit 2 -- disable_mb_aff_fix
// Bit 1 -- canvas_addr_7
// Bit 0 -- constrained_intra_pred_flag for H264
#define HEVC_IQIDCT_CONTROL                        ((0x370e  << 2) + 0xfe320000)
// Bit[31:19] Reserved
// Bit[18] iq_waiting
// Bit[17] iq_om_wr_idx
// Bit[16] iq_om_rd_idx
// Bit[15] iq_om_busy
// Bit[14] iq_om_2_busy
// Bit[13] idx_fifo_0
// Bit[12] idx_fifo_1
// Bit[11] idx_fifo_2
// Bit[10] idx_fifo_3
// Bit[9] idx_fifo_4
// Bit[8] idx_fifo_5
// Bit[7] idx_fifo_6
// Bit[6] idx_fifo_7
// Bit[5:3] idx_fifo_wp
// Bit[2:0] idx_fifo_rp
#define HEVC_IQIDCT_DEBUG_INFO_0                   ((0x370f  << 2) + 0xfe320000)
// For RTL Simulation Only
#define HEVC_DEBLK_CMD                             ((0x3710  << 2) + 0xfe320000)
// Bit[15+16] ds_mc_valid_2
// Bit[14+16] new_idct1_rd_idx_2
// Bit[13+16] new_idct1_wr_idx_2
// Bit[12+16] idct1_buff0_busy_2
// Bit[11+16] idct1_buff1_busy_2
// Bit[10+16] new_idct1_busy_2
// Bit[9+16] iq_om_8val_2
// Bit[8+16] idct1_pipe_busy_2
// Bit[7+16] wait_mb_left_finish_hold_2
// Bit[6+16] new_idct2_rd_idx_2
// Bit[5+16] new_idct2_wr_idx_2
// Bit[4+16] idct2_buff0_busy_2
// Bit[3+16] idct2_buff1_busy_2
// Bit[2+16] idct2_en_2
// Bit[1+16] new_idct2_busy_2
// Bit[0+16] new_idct1_ready_2
// Bit[15] ds_mc_valid_1
// Bit[14] new_idct1_rd_idx_1
// Bit[13] new_idct1_wr_idx_1
// Bit[12] idct1_buff0_busy_1
// Bit[11] idct1_buff1_busy_1
// Bit[10] new_idct1_busy_1
// Bit[9] iq_om_8val_1
// Bit[8] idct1_pipe_busy_1
// Bit[7] wait_mb_left_finish_hold_1
// Bit[6] new_idct2_rd_idx_1
// Bit[5] new_idct2_wr_idx_1
// Bit[4] idct2_buff0_busy_1
// Bit[3] idct2_buff1_busy_1
// Bit[2] idct2_en_1
// Bit[1] new_idct2_busy_1
// Bit[0] new_idct1_ready_1
#define HEVC_IQIDCT_DEBUG_IDCT                     ((0x3711  << 2) + 0xfe320000)
// bit 31 -- convas_enable
// bit 30:24 -- convas_x_count ( 8 pixels / 64 bits )
// bit 23:16 -- convas_y_count
// bit 17 -- I_in_P_prefetch_active
// bit 16 -- force_byte64_bypass
// bit 15   -- dcac_dma_busy
// bit 14   -- dcac_dma_read_cache_active
// bit 13:8 -- dcac_dma_count
// bit 7    -- dcac_dma_rw
// bit 6    -- dcac_skip_read_mode
// bit 5:0  -- dcac_dma_offset
#define HEVC_DCAC_DMA_CTRL                         ((0x3712  << 2) + 0xfe320000)
// when (convas_enable == 0 )
//   bit 31:0 dcac_dma_addr
// when (convas_enable == 1 )
//   bit 31:25 canvas_addr (7 bits)
//   bit 24:12 convas_y_start ( 13 btis )
//   bit 11:0  convas_x_start ( 12 btis )
#define HEVC_DCAC_DMA_ADDRESS                      ((0x3713  << 2) + 0xfe320000)
// bit 7:0 -- dcac_cpu_addr
#define HEVC_DCAC_CPU_ADDRESS                      ((0x3714  << 2) + 0xfe320000)
// bit 31:0 -- dcac_cpu_data
#define HEVC_DCAC_CPU_DATA                         ((0x3715  << 2) + 0xfe320000)
// bit 31:19 -- reserved
// bit 18:16 -- block_num_reg -- Read-Only
// bit 15:0 -- dcac_mb_count
#define HEVC_DCAC_MB_COUNT                         ((0x3716  << 2) + 0xfe320000)
// bit 31:19 -- reserved
//   bit 18 -- iq 3fifo bypass en
// For H264 :
//   bit 17:2 -- h264_quant
//   bit 11:6 -- h264_quant_c
//   bit  5:0 -- h264_quant_c
// For VC1 :
//   bit    17 -- qindex_GT_8
//   bit    16 -- HalfQPStep
//   bit 15:12 -- eQuantMode
//   bit 11:6  -- AltPQuant
//   bit  5:0  -- PQuant
//
#define HEVC_IQ_QUANT                              ((0x3717  << 2) + 0xfe320000)
// bit 31:24  -- bitplane_width
// bit 23:16  -- bitplane_height
// bit 15:14  -- bitplane_start_x
// bit 13:12  -- bitplane_start_y
// bit 11:4   -- reserved
// bit 3:1    -- bitplane_type
// bit 0      -- bitplane_busy
#define HEVC_VC1_BITPLANE_CTL                      ((0x3718  << 2) + 0xfe320000)
// bit 24:16  -- wq_param1
// bit  8: 0  -- wq_param0
#define HEVC_AVSP_IQ_WQ_PARAM_01                   ((0x3719  << 2) + 0xfe320000)
// bit 24:16  -- wq_param3
// bit  8: 0  -- wq_param2
#define HEVC_AVSP_IQ_WQ_PARAM_23                   ((0x371a  << 2) + 0xfe320000)
// bit 24:16  -- wq_param5
// bit  8: 0  -- wq_param4
#define HEVC_AVSP_IQ_WQ_PARAM_45                   ((0x371b  << 2) + 0xfe320000)
// bit    31  -- weight_quant_en
// bit 17:16  -- current_scene_model
// bit 12: 8  -- chroma_qp_delta_cr
// bit  4: 0  -- chroma_qp_delta_cb
#define HEVC_AVSP_IQ_CTL                           ((0x371c  << 2) + 0xfe320000)
// bit 30:28 - rd_buf_wr_addr // Read Only
// bit 27    - Reserved
// bit 26:24 - rd_buf_rd_addr // Read Only
// bit 23:20 - rd_data_pending // Read Only
// bit 19:16 - rd_cache_valid_cnt // Read Only
// bit 15    - Reserved
// bit 14:12 - ddr_byte64_rd_status // READ Only
// bit 11    - Reserved
// bit 10:8  - wr_buf_rd_ptr  // Read Only
// bit  7:4  - wr_buf_cnt     // Read Only
// bit  3:2  - rd_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:invalid_cache
// bit  1:0  - wr_start_mode - 0:64Bytes, 1:32Bytes, 2:pass_through 3:flush
#define HEVC_DCAC_DDR_BYTE64_CTL                   ((0x371d  << 2) + 0xfe320000)
#define HEVC_DCAC_DMA_MIN_ADDR                     ((0x371e  << 2) + 0xfe320000)
#define HEVC_DCAC_DMA_MAX_ADDR                     ((0x371f  << 2) + 0xfe320000)
// bit[31:28] - RV_AI_BUFF_INC  // 6 for normal 12 for MBAFF
// bit[27] - dcac_dma_hw_enable
// bit[26] - dcac_dma_int_use_state
// bit[18] - I_in_P_prefetch_active_disable
// bit[17] - force_top_intra_mv_bypass_disable
// bit[16] - dcac_dma_limit_enable
// bit[15:12] - max_wrrsp // 0 small size, otherwise use RV_AI_BUFF_INC
// bit[11:8] - max_wr_buf_rd_ptr // 0
// bit[7:4] - max_wr_buf_cnt // 7
// bit[3] dcac_dma_comp_busy_wrrsp_en
// bit[2] dcac_dma_comp_busy_wr_buf_rd_ptr_en
// bit[1] dcac_dma_comp_busy_wr_buf_cnt_en
// bit[0] dcac_dma_comp_busy_dma_busy_en
#define HEVC_DCAC_DMA_HW_CTL_CFG                   ((0x3720  << 2) + 0xfe320000)
// bit[31] - inc_pic_mb_count
// bit[30] - dec_pic_mb_count
// bit[15:0] i_pic_mb_count (when not inc_pic_mb_count)
#define HEVC_I_PIC_MB_COUNT_HW                     ((0x3721  << 2) + 0xfe320000)
// bit[9]   dec_mv_cal_ready  // work_with set_mv_cal_ready together
// bit[8]   mb_aff_added_dma
// bit[7]   set_mv_cal_ready  // need to send H264_SET_CLEAR_MV_CAL_READY
// bit[6]   DCAC_PREVIOUS_mb_type_eq_0
// bit[5:4] ai_dma_buffer
// bit[3:2] need_read_top_info
// bit[1:0] read_top_info_state
#define HEVC_DCAC_DMA_HW_INFO                      ((0x3722  << 2) + 0xfe320000)
// bit[31:16] ai_read_offset
// bit[15:0]  ai_write_offset
#define HEVC_DCAC_DMA_HW_OFFSET                    ((0x3723  << 2) + 0xfe320000)
// bit[23:16] mb_width
// bit[15:0] RV_AI_BUFF_START
#define HEVC_DCAC_DMA_HW_BUFF_START                ((0x3724  << 2) + 0xfe320000)
// bit[31:0] NEXT_INTRA_READ_ADDR
#define HEVC_NEXT_INTRA_READ_ADDR_HW               ((0x3725  << 2) + 0xfe320000)
// bit[31] dcac_dma_comp_busy (Read Only)
// bit[30] ai_read_start_update_enable (Write Only) wr_buf_cnt_busy(Read)
// bit[29] ai_write_start_update_enable(Write Only) wr_buf_rd_ptr_busy(Read)
// bit[28] rv_ai_status_update_enable (Write Only) wrrsp_busy(Read)
// bit[27:16] ai_read_start
// bit[15:4]  ai_write_start
// bit[3:0]   rv_ai_status
#define HEVC_DCAC_DMA_HW_CTL                       ((0x3726  << 2) + 0xfe320000)
// bit[31:0] mbbot_addr
#define HEVC_DCAC_DMA_HW_MBBOT_ADDR                ((0x3727  << 2) + 0xfe320000)
// bit[31:16] total_mby
// bit[15:0] DCAC_MBX
#define HEVC_DCAC_DMA_HW_MBXY                      ((0x3728  << 2) + 0xfe320000)
// bit[27:16] - MBX
// bit[15:0]  - slice_mb_count
#define HEVC_SET_HW_TLR                            ((0x3729  << 2) + 0xfe320000)
// crc check
#define HEVC_VDEC_IQIDCT_CRC_CTL                   ((0x372a  << 2) + 0xfe320000)
#define HEVC_VDEC_IQIDCT_CRC_SEED                  ((0x372b  << 2) + 0xfe320000)
#define HEVC_VDEC_IQIDCT_CRC                       ((0x372c  << 2) + 0xfe320000)
//======================================
//  VCOP Control Register Bits
//
//======================================
    //`define IQIDCT_RESET	    16'h0001	    // Bit 0
//======================================
//  QP Control Register Bits
//
//======================================
// Duplicate Address:  When actually used
// please move to a different address
// `define FLD_DCT_TYPE	    16'h0100	    // Bit 8	0 = Frame DCT; 1 = field DCT
//
// Closing file:  iqidct_regs.h
//
//
// Reading file:  vcpu_regs.h
//
//========================================================================
//  VCPU module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VCPU_CBUS_BASE = 0x13
// -----------------------------------------------
#define HCODEC_MSP                                 ((0x1300  << 2) + 0xfe320000)
#define HCODEC_MPSR                                ((0x1301  << 2) + 0xfe320000)
#define HCODEC_MINT_VEC_BASE                       ((0x1302  << 2) + 0xfe320000)
#define HCODEC_MCPU_INTR_GRP                       ((0x1303  << 2) + 0xfe320000)
#define HCODEC_MCPU_INTR_MSK                       ((0x1304  << 2) + 0xfe320000)
#define HCODEC_MCPU_INTR_REQ                       ((0x1305  << 2) + 0xfe320000)
#define HCODEC_MPC_P                               ((0x1306  << 2) + 0xfe320000)
#define HCODEC_MPC_D                               ((0x1307  << 2) + 0xfe320000)
#define HCODEC_MPC_E                               ((0x1308  << 2) + 0xfe320000)
#define HCODEC_MPC_W                               ((0x1309  << 2) + 0xfe320000)
#define HCODEC_MINDEX0_REG                         ((0x130a  << 2) + 0xfe320000)
#define HCODEC_MINDEX1_REG                         ((0x130b  << 2) + 0xfe320000)
#define HCODEC_MINDEX2_REG                         ((0x130c  << 2) + 0xfe320000)
#define HCODEC_MINDEX3_REG                         ((0x130d  << 2) + 0xfe320000)
#define HCODEC_MINDEX4_REG                         ((0x130e  << 2) + 0xfe320000)
#define HCODEC_MINDEX5_REG                         ((0x130f  << 2) + 0xfe320000)
#define HCODEC_MINDEX6_REG                         ((0x1310  << 2) + 0xfe320000)
#define HCODEC_MINDEX7_REG                         ((0x1311  << 2) + 0xfe320000)
#define HCODEC_MMIN_REG                            ((0x1312  << 2) + 0xfe320000)
#define HCODEC_MMAX_REG                            ((0x1313  << 2) + 0xfe320000)
#define HCODEC_MBREAK0_REG                         ((0x1314  << 2) + 0xfe320000)
#define HCODEC_MBREAK1_REG                         ((0x1315  << 2) + 0xfe320000)
#define HCODEC_MBREAK2_REG                         ((0x1316  << 2) + 0xfe320000)
#define HCODEC_MBREAK3_REG                         ((0x1317  << 2) + 0xfe320000)
#define HCODEC_MBREAK_TYPE                         ((0x1318  << 2) + 0xfe320000)
#define HCODEC_MBREAK_CTRL                         ((0x1319  << 2) + 0xfe320000)
#define HCODEC_MBREAK_STAUTS                       ((0x131a  << 2) + 0xfe320000)
#define HCODEC_MDB_ADDR_REG                        ((0x131b  << 2) + 0xfe320000)
#define HCODEC_MDB_DATA_REG                        ((0x131c  << 2) + 0xfe320000)
#define HCODEC_MDB_CTRL                            ((0x131d  << 2) + 0xfe320000)
#define HCODEC_MSFTINT0                            ((0x131e  << 2) + 0xfe320000)
#define HCODEC_MSFTINT1                            ((0x131f  << 2) + 0xfe320000)
#define HCODEC_CSP                                 ((0x1320  << 2) + 0xfe320000)
#define HCODEC_CPSR                                ((0x1321  << 2) + 0xfe320000)
#define HCODEC_CINT_VEC_BASE                       ((0x1322  << 2) + 0xfe320000)
#define HCODEC_CCPU_INTR_GRP                       ((0x1323  << 2) + 0xfe320000)
#define HCODEC_CCPU_INTR_MSK                       ((0x1324  << 2) + 0xfe320000)
#define HCODEC_CCPU_INTR_REQ                       ((0x1325  << 2) + 0xfe320000)
#define HCODEC_CPC_P                               ((0x1326  << 2) + 0xfe320000)
#define HCODEC_CPC_D                               ((0x1327  << 2) + 0xfe320000)
#define HCODEC_CPC_E                               ((0x1328  << 2) + 0xfe320000)
#define HCODEC_CPC_W                               ((0x1329  << 2) + 0xfe320000)
#define HCODEC_CINDEX0_REG                         ((0x132a  << 2) + 0xfe320000)
#define HCODEC_CINDEX1_REG                         ((0x132b  << 2) + 0xfe320000)
#define HCODEC_CINDEX2_REG                         ((0x132c  << 2) + 0xfe320000)
#define HCODEC_CINDEX3_REG                         ((0x132d  << 2) + 0xfe320000)
#define HCODEC_CINDEX4_REG                         ((0x132e  << 2) + 0xfe320000)
#define HCODEC_CINDEX5_REG                         ((0x132f  << 2) + 0xfe320000)
#define HCODEC_CINDEX6_REG                         ((0x1330  << 2) + 0xfe320000)
#define HCODEC_CINDEX7_REG                         ((0x1331  << 2) + 0xfe320000)
#define HCODEC_CMIN_REG                            ((0x1332  << 2) + 0xfe320000)
#define HCODEC_CMAX_REG                            ((0x1333  << 2) + 0xfe320000)
#define HCODEC_CBREAK0_REG                         ((0x1334  << 2) + 0xfe320000)
#define HCODEC_CBREAK1_REG                         ((0x1335  << 2) + 0xfe320000)
#define HCODEC_CBREAK2_REG                         ((0x1336  << 2) + 0xfe320000)
#define HCODEC_CBREAK3_REG                         ((0x1337  << 2) + 0xfe320000)
#define HCODEC_CBREAK_TYPE                         ((0x1338  << 2) + 0xfe320000)
#define HCODEC_CBREAK_CTRL                         ((0x1339  << 2) + 0xfe320000)
#define HCODEC_CBREAK_STAUTS                       ((0x133a  << 2) + 0xfe320000)
#define HCODEC_CDB_ADDR_REG                        ((0x133b  << 2) + 0xfe320000)
#define HCODEC_CDB_DATA_REG                        ((0x133c  << 2) + 0xfe320000)
#define HCODEC_CDB_CTRL                            ((0x133d  << 2) + 0xfe320000)
#define HCODEC_CSFTINT0                            ((0x133e  << 2) + 0xfe320000)
#define HCODEC_CSFTINT1                            ((0x133f  << 2) + 0xfe320000)
#define HCODEC_IMEM_DMA_CTRL                       ((0x1340  << 2) + 0xfe320000)
#define HCODEC_IMEM_DMA_ADR                        ((0x1341  << 2) + 0xfe320000)
#define HCODEC_IMEM_DMA_COUNT                      ((0x1342  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_imem
// bit[21:16] A_id_imem
// bit[11:0] wrrsp_count_imem (reserved)
#define HCODEC_WRRSP_IMEM                          ((0x1343  << 2) + 0xfe320000)
#define HCODEC_LMEM_DMA_CTRL                       ((0x1350  << 2) + 0xfe320000)
#define HCODEC_LMEM_DMA_ADR                        ((0x1351  << 2) + 0xfe320000)
#define HCODEC_LMEM_DMA_COUNT                      ((0x1352  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_lmem
// bit[21:16] A_id_lmem
// bit[11:0] wrrsp_count_lmem
#define HCODEC_WRRSP_LMEM                          ((0x1353  << 2) + 0xfe320000)
#define HCODEC_MAC_CTRL1                           ((0x1360  << 2) + 0xfe320000)
#define HCODEC_ACC0REG1                            ((0x1361  << 2) + 0xfe320000)
#define HCODEC_ACC1REG1                            ((0x1362  << 2) + 0xfe320000)
#define HCODEC_MAC_CTRL2                           ((0x1370  << 2) + 0xfe320000)
#define HCODEC_ACC0REG2                            ((0x1371  << 2) + 0xfe320000)
#define HCODEC_ACC1REG2                            ((0x1372  << 2) + 0xfe320000)
#define HCODEC_CPU_TRACE                           ((0x1380  << 2) + 0xfe320000)
//
// Closing file:  vcpu_regs.h
//
//
// Reading file:  vcpu_regs.h
//
//========================================================================
//  VCPU module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VCPU_CBUS_BASE = 0x13
// -----------------------------------------------
#define VDEC2_MSP                                  ((0x1300  << 2) + 0xfe320000)
#define VDEC2_MPSR                                 ((0x1301  << 2) + 0xfe320000)
#define VDEC2_MINT_VEC_BASE                        ((0x1302  << 2) + 0xfe320000)
#define VDEC2_MCPU_INTR_GRP                        ((0x1303  << 2) + 0xfe320000)
#define VDEC2_MCPU_INTR_MSK                        ((0x1304  << 2) + 0xfe320000)
#define VDEC2_MCPU_INTR_REQ                        ((0x1305  << 2) + 0xfe320000)
#define VDEC2_MPC_P                                ((0x1306  << 2) + 0xfe320000)
#define VDEC2_MPC_D                                ((0x1307  << 2) + 0xfe320000)
#define VDEC2_MPC_E                                ((0x1308  << 2) + 0xfe320000)
#define VDEC2_MPC_W                                ((0x1309  << 2) + 0xfe320000)
#define VDEC2_MINDEX0_REG                          ((0x130a  << 2) + 0xfe320000)
#define VDEC2_MINDEX1_REG                          ((0x130b  << 2) + 0xfe320000)
#define VDEC2_MINDEX2_REG                          ((0x130c  << 2) + 0xfe320000)
#define VDEC2_MINDEX3_REG                          ((0x130d  << 2) + 0xfe320000)
#define VDEC2_MINDEX4_REG                          ((0x130e  << 2) + 0xfe320000)
#define VDEC2_MINDEX5_REG                          ((0x130f  << 2) + 0xfe320000)
#define VDEC2_MINDEX6_REG                          ((0x1310  << 2) + 0xfe320000)
#define VDEC2_MINDEX7_REG                          ((0x1311  << 2) + 0xfe320000)
#define VDEC2_MMIN_REG                             ((0x1312  << 2) + 0xfe320000)
#define VDEC2_MMAX_REG                             ((0x1313  << 2) + 0xfe320000)
#define VDEC2_MBREAK0_REG                          ((0x1314  << 2) + 0xfe320000)
#define VDEC2_MBREAK1_REG                          ((0x1315  << 2) + 0xfe320000)
#define VDEC2_MBREAK2_REG                          ((0x1316  << 2) + 0xfe320000)
#define VDEC2_MBREAK3_REG                          ((0x1317  << 2) + 0xfe320000)
#define VDEC2_MBREAK_TYPE                          ((0x1318  << 2) + 0xfe320000)
#define VDEC2_MBREAK_CTRL                          ((0x1319  << 2) + 0xfe320000)
#define VDEC2_MBREAK_STAUTS                        ((0x131a  << 2) + 0xfe320000)
#define VDEC2_MDB_ADDR_REG                         ((0x131b  << 2) + 0xfe320000)
#define VDEC2_MDB_DATA_REG                         ((0x131c  << 2) + 0xfe320000)
#define VDEC2_MDB_CTRL                             ((0x131d  << 2) + 0xfe320000)
#define VDEC2_MSFTINT0                             ((0x131e  << 2) + 0xfe320000)
#define VDEC2_MSFTINT1                             ((0x131f  << 2) + 0xfe320000)
#define VDEC2_CSP                                  ((0x1320  << 2) + 0xfe320000)
#define VDEC2_CPSR                                 ((0x1321  << 2) + 0xfe320000)
#define VDEC2_CINT_VEC_BASE                        ((0x1322  << 2) + 0xfe320000)
#define VDEC2_CCPU_INTR_GRP                        ((0x1323  << 2) + 0xfe320000)
#define VDEC2_CCPU_INTR_MSK                        ((0x1324  << 2) + 0xfe320000)
#define VDEC2_CCPU_INTR_REQ                        ((0x1325  << 2) + 0xfe320000)
#define VDEC2_CPC_P                                ((0x1326  << 2) + 0xfe320000)
#define VDEC2_CPC_D                                ((0x1327  << 2) + 0xfe320000)
#define VDEC2_CPC_E                                ((0x1328  << 2) + 0xfe320000)
#define VDEC2_CPC_W                                ((0x1329  << 2) + 0xfe320000)
#define VDEC2_CINDEX0_REG                          ((0x132a  << 2) + 0xfe320000)
#define VDEC2_CINDEX1_REG                          ((0x132b  << 2) + 0xfe320000)
#define VDEC2_CINDEX2_REG                          ((0x132c  << 2) + 0xfe320000)
#define VDEC2_CINDEX3_REG                          ((0x132d  << 2) + 0xfe320000)
#define VDEC2_CINDEX4_REG                          ((0x132e  << 2) + 0xfe320000)
#define VDEC2_CINDEX5_REG                          ((0x132f  << 2) + 0xfe320000)
#define VDEC2_CINDEX6_REG                          ((0x1330  << 2) + 0xfe320000)
#define VDEC2_CINDEX7_REG                          ((0x1331  << 2) + 0xfe320000)
#define VDEC2_CMIN_REG                             ((0x1332  << 2) + 0xfe320000)
#define VDEC2_CMAX_REG                             ((0x1333  << 2) + 0xfe320000)
#define VDEC2_CBREAK0_REG                          ((0x1334  << 2) + 0xfe320000)
#define VDEC2_CBREAK1_REG                          ((0x1335  << 2) + 0xfe320000)
#define VDEC2_CBREAK2_REG                          ((0x1336  << 2) + 0xfe320000)
#define VDEC2_CBREAK3_REG                          ((0x1337  << 2) + 0xfe320000)
#define VDEC2_CBREAK_TYPE                          ((0x1338  << 2) + 0xfe320000)
#define VDEC2_CBREAK_CTRL                          ((0x1339  << 2) + 0xfe320000)
#define VDEC2_CBREAK_STAUTS                        ((0x133a  << 2) + 0xfe320000)
#define VDEC2_CDB_ADDR_REG                         ((0x133b  << 2) + 0xfe320000)
#define VDEC2_CDB_DATA_REG                         ((0x133c  << 2) + 0xfe320000)
#define VDEC2_CDB_CTRL                             ((0x133d  << 2) + 0xfe320000)
#define VDEC2_CSFTINT0                             ((0x133e  << 2) + 0xfe320000)
#define VDEC2_CSFTINT1                             ((0x133f  << 2) + 0xfe320000)
#define VDEC2_IMEM_DMA_CTRL                        ((0x1340  << 2) + 0xfe320000)
#define VDEC2_IMEM_DMA_ADR                         ((0x1341  << 2) + 0xfe320000)
#define VDEC2_IMEM_DMA_COUNT                       ((0x1342  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_imem
// bit[21:16] A_id_imem
// bit[11:0] wrrsp_count_imem (reserved)
#define VDEC2_WRRSP_IMEM                           ((0x1343  << 2) + 0xfe320000)
#define VDEC2_LMEM_DMA_CTRL                        ((0x1350  << 2) + 0xfe320000)
#define VDEC2_LMEM_DMA_ADR                         ((0x1351  << 2) + 0xfe320000)
#define VDEC2_LMEM_DMA_COUNT                       ((0x1352  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_lmem
// bit[21:16] A_id_lmem
// bit[11:0] wrrsp_count_lmem
#define VDEC2_WRRSP_LMEM                           ((0x1353  << 2) + 0xfe320000)
#define VDEC2_MAC_CTRL1                            ((0x1360  << 2) + 0xfe320000)
#define VDEC2_ACC0REG1                             ((0x1361  << 2) + 0xfe320000)
#define VDEC2_ACC1REG1                             ((0x1362  << 2) + 0xfe320000)
#define VDEC2_MAC_CTRL2                            ((0x1370  << 2) + 0xfe320000)
#define VDEC2_ACC0REG2                             ((0x1371  << 2) + 0xfe320000)
#define VDEC2_ACC1REG2                             ((0x1372  << 2) + 0xfe320000)
#define VDEC2_CPU_TRACE                            ((0x1380  << 2) + 0xfe320000)
//
// Closing file:  vcpu_regs.h
//
//
// Reading file:  vcpu_regs.h
//
//========================================================================
//  VCPU module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_VDEC_VCPU_CBUS_BASE = 0x13
// -----------------------------------------------
#define HEVC_MSP                                   ((0x3300  << 2) + 0xfe320000)
#define HEVC_MPSR                                  ((0x3301  << 2) + 0xfe320000)
#define HEVC_MINT_VEC_BASE                         ((0x3302  << 2) + 0xfe320000)
#define HEVC_MCPU_INTR_GRP                         ((0x3303  << 2) + 0xfe320000)
#define HEVC_MCPU_INTR_MSK                         ((0x3304  << 2) + 0xfe320000)
#define HEVC_MCPU_INTR_REQ                         ((0x3305  << 2) + 0xfe320000)
#define HEVC_MPC_P                                 ((0x3306  << 2) + 0xfe320000)
#define HEVC_MPC_D                                 ((0x3307  << 2) + 0xfe320000)
#define HEVC_MPC_E                                 ((0x3308  << 2) + 0xfe320000)
#define HEVC_MPC_W                                 ((0x3309  << 2) + 0xfe320000)
#define HEVC_MINDEX0_REG                           ((0x330a  << 2) + 0xfe320000)
#define HEVC_MINDEX1_REG                           ((0x330b  << 2) + 0xfe320000)
#define HEVC_MINDEX2_REG                           ((0x330c  << 2) + 0xfe320000)
#define HEVC_MINDEX3_REG                           ((0x330d  << 2) + 0xfe320000)
#define HEVC_MINDEX4_REG                           ((0x330e  << 2) + 0xfe320000)
#define HEVC_MINDEX5_REG                           ((0x330f  << 2) + 0xfe320000)
#define HEVC_MINDEX6_REG                           ((0x3310  << 2) + 0xfe320000)
#define HEVC_MINDEX7_REG                           ((0x3311  << 2) + 0xfe320000)
#define HEVC_MMIN_REG                              ((0x3312  << 2) + 0xfe320000)
#define HEVC_MMAX_REG                              ((0x3313  << 2) + 0xfe320000)
#define HEVC_MBREAK0_REG                           ((0x3314  << 2) + 0xfe320000)
#define HEVC_MBREAK1_REG                           ((0x3315  << 2) + 0xfe320000)
#define HEVC_MBREAK2_REG                           ((0x3316  << 2) + 0xfe320000)
#define HEVC_MBREAK3_REG                           ((0x3317  << 2) + 0xfe320000)
#define HEVC_MBREAK_TYPE                           ((0x3318  << 2) + 0xfe320000)
#define HEVC_MBREAK_CTRL                           ((0x3319  << 2) + 0xfe320000)
#define HEVC_MBREAK_STAUTS                         ((0x331a  << 2) + 0xfe320000)
#define HEVC_MDB_ADDR_REG                          ((0x331b  << 2) + 0xfe320000)
#define HEVC_MDB_DATA_REG                          ((0x331c  << 2) + 0xfe320000)
#define HEVC_MDB_CTRL                              ((0x331d  << 2) + 0xfe320000)
#define HEVC_MSFTINT0                              ((0x331e  << 2) + 0xfe320000)
#define HEVC_MSFTINT1                              ((0x331f  << 2) + 0xfe320000)
#define HEVC_CSP                                   ((0x3320  << 2) + 0xfe320000)
#define HEVC_CPSR                                  ((0x3321  << 2) + 0xfe320000)
#define HEVC_CINT_VEC_BASE                         ((0x3322  << 2) + 0xfe320000)
#define HEVC_CCPU_INTR_GRP                         ((0x3323  << 2) + 0xfe320000)
#define HEVC_CCPU_INTR_MSK                         ((0x3324  << 2) + 0xfe320000)
#define HEVC_CCPU_INTR_REQ                         ((0x3325  << 2) + 0xfe320000)
#define HEVC_CPC_P                                 ((0x3326  << 2) + 0xfe320000)
#define HEVC_CPC_D                                 ((0x3327  << 2) + 0xfe320000)
#define HEVC_CPC_E                                 ((0x3328  << 2) + 0xfe320000)
#define HEVC_CPC_W                                 ((0x3329  << 2) + 0xfe320000)
#define HEVC_CINDEX0_REG                           ((0x332a  << 2) + 0xfe320000)
#define HEVC_CINDEX1_REG                           ((0x332b  << 2) + 0xfe320000)
#define HEVC_CINDEX2_REG                           ((0x332c  << 2) + 0xfe320000)
#define HEVC_CINDEX3_REG                           ((0x332d  << 2) + 0xfe320000)
#define HEVC_CINDEX4_REG                           ((0x332e  << 2) + 0xfe320000)
#define HEVC_CINDEX5_REG                           ((0x332f  << 2) + 0xfe320000)
#define HEVC_CINDEX6_REG                           ((0x3330  << 2) + 0xfe320000)
#define HEVC_CINDEX7_REG                           ((0x3331  << 2) + 0xfe320000)
#define HEVC_CMIN_REG                              ((0x3332  << 2) + 0xfe320000)
#define HEVC_CMAX_REG                              ((0x3333  << 2) + 0xfe320000)
#define HEVC_CBREAK0_REG                           ((0x3334  << 2) + 0xfe320000)
#define HEVC_CBREAK1_REG                           ((0x3335  << 2) + 0xfe320000)
#define HEVC_CBREAK2_REG                           ((0x3336  << 2) + 0xfe320000)
#define HEVC_CBREAK3_REG                           ((0x3337  << 2) + 0xfe320000)
#define HEVC_CBREAK_TYPE                           ((0x3338  << 2) + 0xfe320000)
#define HEVC_CBREAK_CTRL                           ((0x3339  << 2) + 0xfe320000)
#define HEVC_CBREAK_STAUTS                         ((0x333a  << 2) + 0xfe320000)
#define HEVC_CDB_ADDR_REG                          ((0x333b  << 2) + 0xfe320000)
#define HEVC_CDB_DATA_REG                          ((0x333c  << 2) + 0xfe320000)
#define HEVC_CDB_CTRL                              ((0x333d  << 2) + 0xfe320000)
#define HEVC_CSFTINT0                              ((0x333e  << 2) + 0xfe320000)
#define HEVC_CSFTINT1                              ((0x333f  << 2) + 0xfe320000)
#define HEVC_IMEM_DMA_CTRL                         ((0x3340  << 2) + 0xfe320000)
#define HEVC_IMEM_DMA_ADR                          ((0x3341  << 2) + 0xfe320000)
#define HEVC_IMEM_DMA_COUNT                        ((0x3342  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_imem
// bit[21:16] A_id_imem
// bit[11:0] wrrsp_count_imem (reserved)
#define HEVC_WRRSP_IMEM                            ((0x3343  << 2) + 0xfe320000)
#define HEVC_LMEM_DMA_CTRL                         ((0x3350  << 2) + 0xfe320000)
#define HEVC_LMEM_DMA_ADR                          ((0x3351  << 2) + 0xfe320000)
#define HEVC_LMEM_DMA_COUNT                        ((0x3352  << 2) + 0xfe320000)
// bit[29:24] A_brst_num_lmem
// bit[21:16] A_id_lmem
// bit[11:0] wrrsp_count_lmem
#define HEVC_WRRSP_LMEM                            ((0x3353  << 2) + 0xfe320000)
#define HEVC_MAC_CTRL1                             ((0x3360  << 2) + 0xfe320000)
#define HEVC_ACC0REG1                              ((0x3361  << 2) + 0xfe320000)
#define HEVC_ACC1REG1                              ((0x3362  << 2) + 0xfe320000)
#define HEVC_MAC_CTRL2                             ((0x3370  << 2) + 0xfe320000)
#define HEVC_ACC0REG2                              ((0x3371  << 2) + 0xfe320000)
#define HEVC_ACC1REG2                              ((0x3372  << 2) + 0xfe320000)
#define HEVC_CPU_TRACE                             ((0x3380  << 2) + 0xfe320000)
//
// Closing file:  vcpu_regs.h
//
//
// Reading file:  henc_regs.h
//
//========================================================================
//  MDEC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_HENC_CBUS_BASE = 0x0a
// -----------------------------------------------
#define HCODEC_HENC_SCRATCH_0                      ((0x1ac0  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_1                      ((0x1ac1  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_2                      ((0x1ac2  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_3                      ((0x1ac3  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_4                      ((0x1ac4  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_5                      ((0x1ac5  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_6                      ((0x1ac6  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_7                      ((0x1ac7  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_8                      ((0x1ac8  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_9                      ((0x1ac9  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_A                      ((0x1aca  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_B                      ((0x1acb  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_C                      ((0x1acc  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_D                      ((0x1acd  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_E                      ((0x1ace  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_F                      ((0x1acf  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_G                      ((0x1ad0  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_H                      ((0x1ad1  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_I                      ((0x1ad2  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_J                      ((0x1ad3  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_K                      ((0x1ad4  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_L                      ((0x1ad5  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_M                      ((0x1ad6  << 2) + 0xfe320000)
#define HCODEC_HENC_SCRATCH_N                      ((0x1ad7  << 2) + 0xfe320000)
// bit [7:0] data_feed_buff_id
#define HCODEC_IE_DATA_FEED_BUFF_INFO              ((0x1ad8  << 2) + 0xfe320000)
//
// Closing file:  henc_regs.h
//
//
// Reading file:  vlc_regs.h
//
//========================================================================
//  VLC module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_VLC_CBUS_BASE = 0x0d
// -----------------------------------------------
// Bit[31:28] - henc_status
// Bit[27:9] - reserved
// Bit[8]    disable_UVLC_SKIP_fix
// Bit[7]    mc_hcmd_buff_enable
// Bit[6]    mc_hcmd_use_mc_hcmd_buff
// Bit[5]    mc_hcmd_use_mc_hcmd_hw_start
// Bit[4]    no_mc_out_null_non_skipped_mb
// Bit[3]    mc_out_even_skipped_mb
// Bit[2] - hcmd_enable
// Bit[1] - vlc_control_enable (0 will treat as soft_reset)
// Bit[0] - vlc_input_enable (enable input interface)
#define HCODEC_VLC_STATUS_CTRL                     ((0x1d00  << 2) + 0xfe320000)
// Bit [31]  - small_luma_ignore_chroma
// Bit[30:16] - Reserved
// Bit [15]  - enable_free_clk_mc_hcmd_buff
// Bit [14]  - enable_free_clk_reg
// Bit [13]  - enable_free_clk_stream
// Bit [12]  - enable_free_clk_pre_buff
// Bit [11]  - enable_free_clk_vb_buff
// Bit [10]  - enable_free_clk_dc_input
// Bit [9]   - enable_free_clk_input
// Bit [8]   - enable_free_clk_mv_cal
// Bit [7]   - enable_free_clk_status
// Bit [6]   - enable_free_clk_mc_dblk_cmd_if
// Bit [5]   - disable_mvd_enc_finished
// Bit [4]   - I16MB_share_ipred_mode_with_I4MB
// Bit [3]   - fixed_picture_qp
// Bit [2]   - use_set_b8_mode ( not used now)
// Bit [1]   - use_set_mb_skip_run
// Bit [0]   - pop_coeff_even_all_zero
#define HCODEC_VLC_CONFIG                          ((0x1d01  << 2) + 0xfe320000)
// --------------------------------------------
// Bitstream DDR Interface
// --------------------------------------------
#define HCODEC_VLC_VB_START_PTR                    ((0x1d10  << 2) + 0xfe320000)
#define HCODEC_VLC_VB_END_PTR                      ((0x1d11  << 2) + 0xfe320000)
#define HCODEC_VLC_VB_WR_PTR                       ((0x1d12  << 2) + 0xfe320000)
// Read Only, VLC_VB_SW_RD_PTR or VLC_VB_HW_RD_PTR
#define HCODEC_VLC_VB_RD_PTR                       ((0x1d13  << 2) + 0xfe320000)
#define HCODEC_VLC_VB_SW_RD_PTR                    ((0x1d14  << 2) + 0xfe320000)
// Read Only
#define HCODEC_VLC_VB_LEFT                         ((0x1d15  << 2) + 0xfe320000)
// VB FIFO Control
// bit  [31:24] vb_full_int_enable_cpu[7:0]
// bit  [23:16] vb_full_int_enable_amrisc[7:0]
//   -bit 23 Video BUFFER LEFT < 0x400 Bytes
//   -bit 22 Video BUFFER LEFT < 0x200 Bytes
//   -bit 21 Video BUFFER LEFT < 0x100 Bytes
//   -bit 20 Video BUFFER LEFT < 0x80 Bytes
//   -bit 19 Video BUFFER LEFT < 0x40 Bytes
//   -bit 18 Video BUFFER LEFT < 0x20 Bytes
//   -bit 17 vbfifo left  < 16 double words (8x64bits)
//   -bit 16 vbfifo left  < 8 double words (4x64bits)
// bit  [15]    wr_ptr_int_enable_cpu
// bit  [14]    wr_ptr_int_enable_amrisc
// bit  [13]    wr_ptr_int (Read Only, write 1 will clear)
// bit  [12]    vb_full_int_enable_cpu(Read Only)
// bit  [11]    vb_full_int_enable_amrisc(Read Only)
// bit  [10]    reserved
// bit  [9]     use_vb_hw_rd_ptr
// bit  [8]     vb_always_ready Set to 1 to ignore vb_level blocking DDR write
// bit  [7]     vb_ready_for_transfer (Read Only)
// bit  [6]     data_ready_for_transfer (Read Only)
// bits [5:3]   vb_endian       Set VB Endian inside DDR memory
// bit  [2]     vb_write_busy   Read Only - indicate DDR write busy
// bit  [1]     vb_write_en     Set to 1 to enable writing data to DDR memory
// bit  [0]     vb_soft_reset   Soft reset
#define HCODEC_VLC_VB_CONTROL                      ((0x1d16  << 2) + 0xfe320000)
// bit 31    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request  // default : 0
// bit 30    A_urgent  // default : 0
// bit 29:24 A_brst_num // default : 0x3f
// bit 23:22 reserved
// bit 21:16 A_id  // default : 0x20
// bit 15:0  vb_left_hold // default : 0
#define HCODEC_VLC_VB_MEM_CTL                      ((0x1d17  << 2) + 0xfe320000)
// vb_wr_ptr address to generate interrupt
#define HCODEC_VLC_VB_INT_PTR                      ((0x1d18  << 2) + 0xfe320000)
// bit[31:12] reserved
// bit[11:0] vlc_wrrsp_count
#define HCODEC_VLC_WRRSP                           ((0x1d19  << 2) + 0xfe320000)
#define HCODEC_VLC_TOTAL_BYTES                     ((0x1d1a  << 2) + 0xfe320000)
// bit  [31:26] reserved
// bit  [25]    vb_flush
// bit  [24]    vb_reg_ready
// bit  [23:16] vb_buff_left     -- Read only
// bit  [15:8]  vb_buff_wr_point -- RW
// bit  [7:0]   vb_buff_rd_point -- RW
#define HCODEC_VLC_VB_BUFF                         ((0x1d1b  << 2) + 0xfe320000)
// bit[31]    flush_vlc_pre_buff
// bit[30:27] reserved
// bit[26:24] vb_pre_buff_level
// bit[23:0]  vb_pre_buff_data[55:32]
#define HCODEC_VLC_VB_PRE_BUFF_HI                  ((0x1d1c  << 2) + 0xfe320000)
// bit[31:0] vb_pre_buff_data[31:0]
#define HCODEC_VLC_VB_PRE_BUFF_LOW                 ((0x1d1d  << 2) + 0xfe320000)
// bit[31]    stream_encap_enable  // 0x0000(00-03) will be changed to 0x000003(00-03) if enabled
// bit[30:29] stream_encap_delay   // delay bytes for encap used
// bit[28:24] stream_buff_point
// bit[23:0]  stream_buff_data
#define HCODEC_VLC_STREAM_BUFF                     ((0x1d1e  << 2) + 0xfe320000)
// bit[31]    push_stream_block - Read Only (Will set if vb_buff full)
// bit[30]    push_stream_busy  - Read Only (busy when output one byte from stream_buf (max 2 clocks for 8 bits push)
// bit[29:28] stream_encap_status - Read Only
// bit[27:21] reserved
// Long Mode : (Amrisc need movilo and mvihi high to set stream_info)
//   bit[20:16] push_stream_long_length (0 or 31 : Mid or Short mode)
//   bit[15:0]  push_stream_data
// Mid Mode : (Amrisc need movi to set stream_info)
//   bit[15:12]] push_stream_mid_length (1-12 : mid mode active, 0-short mode, 15 - byte align)
//   bit[11:0]  push_stream_data
// Short Mode : (Amrisc can use mtspi to push stream directly)
//   bit[7:5] push_stream_short_length (0-5 : short length, else - invalid)
//   bit[4:0]  push_stream_data
#define HCODEC_VLC_PUSH_STREAM                     ((0x1d1f  << 2) + 0xfe320000)
// bit[15:8] ELEMENT_LENGTH
// bit[7:1]  reserved
// bit[0]  Write - push start, Read - Push Busy
#define HCODEC_VLC_PUSH_ELEMENT                    ((0x1d20  << 2) + 0xfe320000)
#define HCODEC_VLC_ELEMENT_DATA                    ((0x1d21  << 2) + 0xfe320000)
// bit[9] reset_last_dquant_ne_zero
// bit[8] set_last_dquant_ne_zero
// bit[7] hcmd_intra_use_sw_info
// bit[6] hcmd_use_sw_info
// bit[5] always_use_info_0_cbp_blk
// bit[4] always_update_info_0_cbp_blk
// bit[3] reset_left_mb_wr
// bit[2] reset_top_mb_wr
// bit[1] set_left_mb_wr
// bit[0] set_top_mb_wr
#define HCODEC_VLC_SPECIAL_CTL                     ((0x1d22  << 2) + 0xfe320000)
// bit[28]    left_intra
// bit[27:22] left_quant
// bit[21:16] left_quant_c
// bit[12]    top_intra
// bit[11:6]  top_quant
// bit[5:0]   top_quant_c
#define HCODEC_VLC_HCMD_T_L_INFO                   ((0x1d23  << 2) + 0xfe320000)
// bit[12]    cur_intra
// bit[11:6]  cur_quant
// bit[5:0]   cur_quant_c
#define HCODEC_VLC_HCMD_CUR_INFO                   ((0x1d24  << 2) + 0xfe320000)
// bit[13]    top_left_info_in_data_mv_cal
// bit[12]    only_use_info_0_top_left_in_I
// bit[11]    top_left_info_in_data
// bit[10]    early_mix_mc_hcmd
// bit[9]     update_top_left_mix
// bit[8]     p_top_left_mix
// bit[7]     mv_cal_mixed_type
// bit[6]     mc_hcmd_mixed_type
// bit[5]     use_separate_int_control
// bit[4]     hcmd_intra_use_q_info
// bit[3]     hcmd_left_use_prev_info
// bit[2]     hcmd_use_q_info
// bit[1]     use_q_delta_quant
// bit[0]     detect_I16_from_I4
#define HCODEC_VLC_ADV_CONFIG                      ((0x1d25  << 2) + 0xfe320000)
//   31 - use_hcmd_mb_xy_auto
//23:16 - hcmd_max_mb_x
//15:8  - hcmd_mb_y_auto
// 7:0  - hcmd_mb_x_auto
#define HCODEC_VLC_HCMD_MBXY_AUTO                  ((0x1d26  << 2) + 0xfe320000)
// bit[31:0] vlc_int_control_inter -- will be used when use_separate_int_control is set
#define HCODEC_VLC_INT_CONTROL_INTER               ((0x1d2f  << 2) + 0xfe320000)
// --------------------------------------------
// Picture VLC
// --------------------------------------------
// (&(int|(~AND_enable))|(|(int&OR_enable)))
// bit[31]    OR interrupt Enable Reserved
// bit[30]    OR interrupt Enable for mv_busy
// bit[29]    OR interrupt Enable for b8_mode_busy
// bit[28]    OR interrupt Enable for mb_skip_run_busy
// bit[27]    OR interrupt Enable for cbp_busy
// bit[26]    OR interrupt Enable for Reserved
// bit[25]    OR interrupt Enable for Reserved
// bit[24]    OR interrupt Enable for mb_info_busy
// bit[23]    AND interrupt Enable Reserved
// bit[22]    AND interrupt Enable for mv_busy
// bit[21]    AND interrupt Enable for b8_mode_busy
// bit[20]    AND interrupt Enable for mb_skip_run_busy
// bit[19]    AND interrupt Enable for cbp_busy
// bit[18]    AND interrupt Enable for Reserved
// bit[17]    AND interrupt Enable for Reserved
// bit[16]    AND interrupt Enable for mb_info_busy
// bit[15]    OR interrupt Enable Reserved
// bit[14]    OR interrupt Enable for mvd
// bit[13]    OR interrupt Enable for b8_mode
// bit[12]    OR interrupt Enable for mb_skip_run
// bit[11]    OR interrupt Enable for cbp_ready
// bit[10]    OR interrupt Enable for c_ipred_mode_ready
// bit[9]     OR interrupt Enable for ipred_mode_ready
// bit[8]     OR interrupt Enable for mb_info_ready
// bit[7]     AND interrupt Enable Reserved
// bit[6]     AND interrupt Enable for mvd
// bit[5]     AND interrupt Enable for b8_mode
// bit[4]     AND interrupt Enable for mb_skip_run
// bit[3]     AND interrupt Enable for cbp_ready
// bit[2]     AND interrupt Enable for c_ipred_mode_ready
// bit[1]     AND interrupt Enable for ipred_mode_ready
// bit[0]     AND interrupt Enable for mb_info_ready
#define HCODEC_VLC_INT_CONTROL                     ((0x1d30  << 2) + 0xfe320000)
// Bit[31:16] picture_height
// Bit[15:0]  picture_width
#define HCODEC_VLC_PIC_SIZE                        ((0x1d31  << 2) + 0xfe320000)
// [31:16] Reserved
// [15:3] pic_width_in_mbs_minus1
// [2:0]  picture_type
#define HCODEC_VLC_PIC_INFO                        ((0x1d32  << 2) + 0xfe320000)
// Bit[31:16] MB_NR
// Bit[15:8] MBY
// Bit[7:0] MBX
#define HCODEC_VLC_PIC_POSITION                    ((0x1d33  << 2) + 0xfe320000)
// Bit[31] MV_busy
// Bit[30:6] Reserved
// Bit[15] Reserved
// Bit[14] vlc_input_MV_busy
// Bit[13] vlc_input_b8_mode_busy
// Bit[12] vlc_input_mb_skip_run_busy
// Bit[11] vlc_input_cbp_busy
// Bit[10] Reserved
// Bit[9]  Reserved
// Bit[8] vlc_input_mb_info_busy
// Bit[7] Reserved
// Bit[6] mvd
// Bit[5] b8_mode
// Bit[4] mb_skip_run
// Bit[3] cbp
// Bit[2] c_ipred_mode
// Bit[1] ipred_mode
// Bit[0] mb_info ( mb_type, mb_x, mb_y)
#define HCODEC_VLC_INPUT_STATUS                    ((0x1d34  << 2) + 0xfe320000)
// Bit[31:28] detected_mb_type
// Bit[27:16] mb_y
// Bit[15:4]  mb_x
// Bit[3:0]   mb_type
#define HCODEC_VLC_MB_INFO                         ((0x1d35  << 2) + 0xfe320000)
// command 0 -- no pending
// normal command + 1 is pending command
//
// bit 31:28 -- pending command 7
// bit 27:24 -- pending command 6
// bit 23:20 -- pending command 5
// bit 19:16 -- pending command 4
// bit 15:12 -- pending command 3
// bit 11:8  -- pending command 2
// bit  7:4  -- pending command 1
// bit  3:0  -- pending command 0
#define HCODEC_VLC_ENC_PEND_CMD                    ((0x1d36  << 2) + 0xfe320000)
// For I Slice
// Bit[31:16] Reserved
// Bit[15:0] IntraType
#define HCODEC_HENC_TOP_INFO_0                     ((0x1d37  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_INFO_0                    ((0x1d38  << 2) + 0xfe320000)
// For I Slice
// Bit[31:24] V_nnz
// Bit[23:16] U_nnz
// Bit[15:0]  Y_nnz
#define HCODEC_HENC_TOP_INFO_1                     ((0x1d39  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_INFO_1                    ((0x1d3a  << 2) + 0xfe320000)
// bit[63:0] ipred_mode
#define HCODEC_VLC_IPRED_MODE_HI                   ((0x1d3b  << 2) + 0xfe320000)
#define HCODEC_VLC_IPRED_MODE_LO                   ((0x1d3c  << 2) + 0xfe320000)
// bit[15:8] SE delta quant
// bit[7:0]  UE delta quant
#define HCODEC_VLC_DELTA_QP                        ((0x1d3d  << 2) + 0xfe320000)
// bit[31:16] Reserved
// bit[15:12] Reserved
// bit[11:8] c_ipred_mode
// bit[7:0] cbp
#define HCODEC_VLC_MB_HEADER_INFO                  ((0x1d3e  << 2) + 0xfe320000)
// bit[31:16] mb_skip_run
// bit[15:0]  b8_mode
#define HCODEC_VLC_P_MB_HEADER_INFO                ((0x1d3f  << 2) + 0xfe320000)
// bit[31]    write_ptr_update
// bit[30]    read_ptr_update
// bit[29:20] coeff_buf_level
// bit[19:10] coeff_buf_write_ptr
// bit[9:0]   coeff_buf_read_ptr
#define HCODEC_VLC_COEFF_BUF_STATUS                ((0x1d40  << 2) + 0xfe320000)
// bit[31:10] Reserved
// bit[9:0] read_req_addr
#define HCODEC_VLC_COEFF_RD_REQ                    ((0x1d41  << 2) + 0xfe320000)
// bit[20]   - coeff_buf_read_finished
// bit[19]   - coeff_first
// bit[18:4] - coeff_level
// bit[3:0]  - coeff_run
#define HCODEC_VLC_COEFF                           ((0x1d42  << 2) + 0xfe320000)
// bit[31]    - coeff_info_ready
// bit[30:25] - Reserved
// bit[24:15] - block_begin_addr
// bit[14:11] - trailing_one_sign
// bit[10:6]  - total_coeff
// bit[5:4]   - trailing_ones
// bit[3:0]   - total_zeros
#define HCODEC_VLC_COEFF_INFO                      ((0x1d43  << 2) + 0xfe320000)
// bit[31]    write_ptr_update
// bit[30]    read_ptr_update
// bit[29:25] Reserved
// bit[24:20] dc_buf_level -- 0-16
// bit[19:15] Reserved
// bit[14:10] dc_buf_write_ptr
// bit[9:5]   Reserved
// bit[4:0]   dc_buf_read_ptr
#define HCODEC_VLC_DC_BUF_STATUS                   ((0x1d44  << 2) + 0xfe320000)
// bit[31:10] Reserved
// bit[9:4]   Reserved
// bit[3:0]   read_req_addr
#define HCODEC_VLC_DC_RD_REQ                       ((0x1d45  << 2) + 0xfe320000)
// bit[31:17] - Reserved
// bit[16]   - dc_first
// bit[15:1] - dc_level
// bit[0]    - dc_type  0 - CDC, 1 - LDC
#define HCODEC_VLC_DC                              ((0x1d46  << 2) + 0xfe320000)
// bit[31]    - dc_info_ready
// bit[30:25] - Reserved
// bit[24:20] - Reserved
// bit[19:15] - dc_idx_begin_addr
// bit[14:11] - dc_trailing_one_sign
// bit[10:6]  - dc_total_coeff
// bit[5:4]   - dc_trailing_ones
// bit[3:0]   - dc_total_zeros
#define HCODEC_VLC_DC_INFO                         ((0x1d47  << 2) + 0xfe320000)
// bit[31:4]  - Reserved
// bit[3:0]   - mv_rw_idx  (auto increment when read/write VLC_MV)
#define HCODEC_VLC_MV_INDEX                        ((0x1d48  << 2) + 0xfe320000)
// bit[31:16] - MVY
// bit[15:0]  - MVX
#define HCODEC_VLC_MV                              ((0x1d49  << 2) + 0xfe320000)
// bit[31:16] - MVY
// bitp15:0]  - MVX
// Write to HENC_TOP_MV_0 will cause previous U->UL, UR->U, and UR write
// Read will read U MV only
#define HCODEC_HENC_TOP_MV_0                       ((0x1d4a  << 2) + 0xfe320000)
#define HCODEC_HENC_TOP_MV_1                       ((0x1d4b  << 2) + 0xfe320000)
#define HCODEC_HENC_TOP_MV_2                       ((0x1d4c  << 2) + 0xfe320000)
#define HCODEC_HENC_TOP_MV_3                       ((0x1d4d  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_MV_0                      ((0x1d4e  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_MV_1                      ((0x1d4f  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_MV_2                      ((0x1d50  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_MV_3                      ((0x1d51  << 2) + 0xfe320000)
// Bit[31:1] Reserved
// Bit[0] top_left_mv_ready
#define HCODEC_TOP_LEFT_READY                      ((0x1d52  << 2) + 0xfe320000)
// Bit[31:16] Reserved
// Bit[15:0] mb_skip_run
#define HCODEC_MB_SKIP_RUN                         ((0x1d53  << 2) + 0xfe320000)
// Bit[31:16] Reserved
// Bit[15]    Reserved
// Bit[14:13] rd_struct // 00 - frame, 10 - top field, 11 - bottom field
// Bit[12:11] wr_struct // 00 - frame, 10 - top field, 11 - bottom field
// Bit[10:5]  mv_buff_id
// Bit[4:0]   mv_ref
#define HCODEC_VLC_HCMD_CONFIG                     ((0x1d54  << 2) + 0xfe320000)
// Bit[9:0] h264_dblk_info
#define HCODEC_VLC_HCMD_DBLK_INFO                  ((0x1d55  << 2) + 0xfe320000)
// Bit[3:0] vlc_dbg_idx
#define HCODEC_VLC_DBG_IDX                         ((0x1d56  << 2) + 0xfe320000)
// Read Only
#define HCODEC_VLC_DBG_READ                        ((0x1d57  << 2) + 0xfe320000)
// [   29] RW jpeg_comp2_ac_table_sel.                                                      Default 0.
// [   28] RW jpeg_comp2_dc_table_sel.                                                      Default 0.
// [26:25] RW jpeg_comp2_cnt_max.                                                           Default 0.
// [   24] RW jpeg_comp2_en. Set 1 if the scan will include component 2 (Cr).               Default 0.
// [   21] RW jpeg_comp1_ac_table_sel.                                                      Default 0.
// [   20] RW jpeg_comp1_dc_table_sel.                                                      Default 0.
// [18:17] RW jpeg_comp1_cnt_max.                                                           Default 0.
// [   16] RW jpeg_comp1_en. Set 1 if the scan will include component 1 (Cb).               Default 0.
// [   13] RW jpeg_comp0_ac_table_sel.                                                      Default 0.
// [   12] RW jpeg_comp0_dc_table_sel.                                                      Default 0.
// [10: 9] RW jpeg_comp0_cnt_max.                                                           Default 0.
// [    8] RW jpeg_comp0_en. Set 1 if the scan will include component 0 (Y).                Default 0.
// [    1] W  jpeg_coeff_init. Write 1 to this bit to initialize JPEG run length encoder.
// [    0] RW jpeg_en. 0=Disable JPEG encoder; 1=Enable JPEG encoder.                       Default 0.
#define HCODEC_VLC_JPEG_CTRL                       ((0x1d58  << 2) + 0xfe320000)
// [   13] RW jpeg_coeff_buf_overfl. Write this bit to 1 to clear overfl.
// [   12] RW jpeg_coeff_buf_undrfl. Write this bit to 1 to clear undrfl.
// [   11] R  jpeg_coeff_buf_full.
// [   10] R  jpeg_coeff_buf_empty.
// [ 8: 0] R  jpeg_coeff_buf_level.
#define HCODEC_VLC_JPEG_COEFF_BUF_STAT             ((0x1d59  << 2) + 0xfe320000)
// [   16] RW JPEG HUFFMAN table access mode. 0=Write; 1=Read.  Default 1.
// [ 8: 0] RW JPEG HUFFMAN table addr.                          Default 0.
#define HCODEC_VLC_HUFFMAN_ADDR                    ((0x1d5a  << 2) + 0xfe320000)
// [19: 0] RW JPEG HUFFMAN table data.
#define HCODEC_VLC_HUFFMAN_DATA                    ((0x1d5b  << 2) + 0xfe320000)
// bit[31:0] enc_mv_bits - including b8_mode and mvd
#define HCODEC_VLC_ENC_MV_BITS                     ((0x1d5c  << 2) + 0xfe320000)
// bit[31:0] enc_coeff_bits - including cbp, token, trailing_sign, coeff_enc, h264_totzeros, h264_run
#define HCODEC_VLC_ENC_COEFF_BITS                  ((0x1d5d  << 2) + 0xfe320000)
#define HCODEC_VLC_RESERVED_5E                     ((0x1d5e  << 2) + 0xfe320000)
#define HCODEC_VLC_RESERVED_5F                     ((0x1d5f  << 2) + 0xfe320000)
// ----------------------------------------------------------
// CABAC
// ----------------------------------------------------------
// [15]     h264_biari_init
// [14]     h264_cabac_init
// [13:12]  reserved
// [11:10]  picture_ty
// [9:8]    cabac_init_idc  // should be 0 for  I_SLICE
// [7]      reserved
// [6]      cabac_en
// [5:0]    slice_quant
#define HCODEC_VLC_SLICE_QP                        ((0x1d60  << 2) + 0xfe320000)
// For save mvd[12:0] {mvd_y[6:0], mvd_x[5:0]}
#define HCODEC_HENC_TOP_INFO_2                     ((0x1d61  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_INFO_2                    ((0x1d62  << 2) + 0xfe320000)
#define HCODEC_HENC_TOP_INFO_3                     ((0x1d63  << 2) + 0xfe320000)
#define HCODEC_HENC_LEFT_INFO_3                    ((0x1d64  << 2) + 0xfe320000)
//
// Closing file:  vlc_regs.h
//
//
// Reading file:  qdct_regs.h
//
//========================================================================
//  QDCT module level register offset
//========================================================================
// -----------------------------------------------
// CBUS_BASE:  DOS_HCODEC_QDCT_CBUS_BASE = 0x0f
// -----------------------------------------------
// bit[31:28] - mb_info_state
#define HCODEC_QDCT_STATUS_CTRL                    ((0x1f00  << 2) + 0xfe320000)
// bit[18]    - enable_free_clk_sad_top
// bit[17]    - enable_free_clk_ie_top
// bit[16]    - enable_free_clk_ie_sub
// bit[15]    - enable_free_clk_mc_out
// bit[14]    - enable_free_clk_i_pred_top
// bit[13]    - enable_free_clk_idct_top
// bit[12]    - enable_free_clk_iq_top
// bit[11]    - enable_free_clk_q_top
// bit[10]    - enable_free_clk_dc_buff_8
// bit[9]     - enable_free_clk_dct_top
// bit[8]     - enable_free_clk_mb_info
// bit[7]     - enable_free_clk_mb_buff
// bit[6]     - enable_free_clk_reg
// bit[5]     - ignore_1_include_2nd_half_c
// bit[4]     - ignore_1_include_2nd_half
// bit[3]     - ignore_t_p8x8
// bit[2]     - not_ignore_dc
// bit[1]     - ignore_small_lac_intra
// bit[0]     - disable_fast_zero_block
#define HCODEC_QDCT_CONFIG                         ((0x1f01  << 2) + 0xfe320000)
// bit[31]    - ignore_lac_coeff_en
// bit[30:26] - ignore_lac_coeff_else
// bit[25:21] - ignore_lac_coeff_2
// bit[20:16] - ignore_lac_coeff_1
// bit[15]    - ignore_cac_coeff_en
// bit[14:10] - ignore_cac_coeff_else
// bit[9:5]   - ignore_cac_coeff_2
// bit[4:0]   - ignore_cac_coeff_1
#define HCODEC_IGNORE_CONFIG                       ((0x1f02  << 2) + 0xfe320000)
// bit[31]    - ignore_t_lac_coeff_en
// bit[30:26] - ignore_t_lac_coeff_else
// bit[25:21] - ignore_t_lac_coeff_2
// bit[20:16] - ignore_t_lac_coeff_1
// bit[15]    - ignore_cdc_coeff_en
// bit[14]    - ignore_t_lac_coeff_else_le_3
// bit[13]    - ignore_t_lac_coeff_else_le_4
// bit[12]    - ignore_cdc_only_when_empty_cac_inter
// bit[11]    - ignore_cdc_only_when_one_empty_inter
// bit[10:9]  - ignore_cdc_range_max_inter // 0-0, 1-1, 2,-2, 3-3
// bit[8:7]   - ignore_cdc_abs_max_inter // 0-1, 1-2, 2,-3, 3-4
// bit[6]     - reserved
// bit[5]     - ignore_cdc_only_when_empty_cac_intra
// bit[4]     - ignore_cdc_only_when_one_empty_intra
// bit[3:2]   - ignore_cdc_range_max_intra // 0-0, 1-1, 2,-2, 3-3
// bit[1:0]   - ignore_cdc_abs_max_intra // 0-1, 1-2, 2,-3, 3-4
#define HCODEC_IGNORE_CONFIG_2                     ((0x1f03  << 2) + 0xfe320000)
// --------------------------------------------
// MB DATA DDR Interface
// --------------------------------------------
#define HCODEC_QDCT_MB_START_PTR                   ((0x1f10  << 2) + 0xfe320000)
#define HCODEC_QDCT_MB_END_PTR                     ((0x1f11  << 2) + 0xfe320000)
#define HCODEC_QDCT_MB_WR_PTR                      ((0x1f12  << 2) + 0xfe320000)
#define HCODEC_QDCT_MB_RD_PTR                      ((0x1f13  << 2) + 0xfe320000)
#define HCODEC_QDCT_MB_LEVEL                       ((0x1f14  << 2) + 0xfe320000)
// bit  [31]    disable_mbxy_ie_save
// bit  [30]    no_wait_after_q_cdc
// bit  [29]    ie_start_int_enable
// bit  [28]    ignore_t_p8x8
// bit  [27]    zero_mc_out_null_non_skipped_mb
// bit  [26]    no_mc_out_null_non_skipped_mb
// bit  [25]    mc_out_even_skipped_mb
// bit  [24]    mc_out_wait_cbp_ready
// bit  [23]    mc_out_wait_mb_type_ready
// bit  [22]    i_pred_int_enable
// bit  [21]    intra_sat8_enable
// bit  [20]    ie_sub_enable
// bit  [19]    i_pred_enable
// bit  [18]    iq_enable
// bit  [17]    idct_enable
// bit  [16]    no_zero_coeff_mb
// bit  [15]    add_zero_coeff_block
// bit  [14]    mb_pause_enable
// bit  [13]    q_enable
// bit  [12]    dct_enable
// bit  [11]    ignore_magic_word
// bit  [10]    mb_info_en
// bit  [9]     mb_info_soft_reset
// bit  [8]     mb_always_ready Set to 1 to ignore mb_level blocking DDR read
// bit  [7]     mb_ready_for_transfer (Read Only)
// bit  [6]     data_ready_for_transfer (Read Only)
// bits [5:3]   mb_endian       Set MB Endian inside DDR memory
// bit  [2]     mb_read_busy   Read Only - indicate DDR read busy
// bit  [1]     mb_read_en     Set to 1 to enable reading data from DDR memory
// bit  [0]     mb_soft_reset   Soft reset
#define HCODEC_QDCT_MB_CONTROL                     ((0x1f15  << 2) + 0xfe320000)
// bit 31    transfer_length 0 - 32x64 Bits per request, 1 - 16x64 Bits per request  // default : 0
// bit 30    A_urgent  // default : 0
// bit 29:24 A_brst_num // default : 0x3f
// bit 23    reserved
// bit 22    read_till_zero
// bit 21:16 A_id  // default : 0x21
// bit 15:0  mb_level_hold // default : 0
#define HCODEC_QDCT_MB_MEM_CTL                     ((0x1f16  << 2) + 0xfe320000)
// bit  [31:24] reserved
// bit  [23:16] vb_buff_level     -- Read only
// bit  [15:8]  vb_buff_wr_point -- RW
// bit  [7:0]   vb_buff_rd_point -- RW
#define HCODEC_QDCT_MB_BUFF                        ((0x1f17  << 2) + 0xfe320000)
// bit [31:0] mb infor data begin magic word - default : 0xa55aaa55
#define HCODEC_QDCT_MB_MAGIC_WORD                  ((0x1f18  << 2) + 0xfe320000)
// Read Only Register
// bit[19]   dct_ready_1
// bit[18]   dct_ready_0
// bit[17]   dct_rd_idx
// bit[16]   dct_wr_idx
// bit[15]   dct_srdy
// bit[14]   dct_rrdy
// bit[13]   Reserved
// bit[12:8] dct_block_number
// bit[7:4]  dct_rw_addr
// bit[3:0]  dct_status
#define HCODEC_QDCT_DCT_STATUS                     ((0x1f19  << 2) + 0xfe320000)
// bit[24:23]  vlc_quant_count
// bit[22:16]  vlc_delta_quant_data
// bit[15:10]  vlc_quant_data
// bit[9:4]    vlc_prev_quant_data
// bit[3:0]    q_status
#define HCODEC_QDCT_Q_STATUS                       ((0x1f1a  << 2) + 0xfe320000)
// bit[31:3] Reserved
// bit[2:0]  picture_type
#define HCODEC_QDCT_PIC_INFO                       ((0x1f1b  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:22] I_pic_quant_c
// bit[21:16] I_pic_quant
// bit[15]    reserved
// bit[14:12] quant_rem_c
// bit[11:8]  quant_per_c
// bit[7]     reserved
// bit[6:4]   quant_rem
// bit[3:0]   quant_per
#define HCODEC_QDCT_Q_QUANT_I                      ((0x1f1c  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:22] P_pic_quant_c
// bit[21:16] P_pic_quant
// bit[15]    reserved
// bit[14:12] quant_rem_c
// bit[11:8]  quant_per_c
// bit[7]     reserved
// bit[6:4]   quant_rem
// bit[3:0]   quant_per
#define HCODEC_QDCT_Q_QUANT_P                      ((0x1f1d  << 2) + 0xfe320000)
// bit[31]    mb_info_pause
// bit[30:16] pause_mby
// bit[15:0]  pause_mbx
#define HCODEC_QDCT_MB_PAUSE_CTL                   ((0x1f1e  << 2) + 0xfe320000)
// bit[31]   top_control_ready_i_pred
// bit[30:28]top_dma_status
// bit[27]   top_control_ready_ie
// bit[26:24]Reserved
// bit[23]   ul_mb
// bit[22]   right_mb
// bit[21]   top_mb
// bit[20]   left_mb
// bit[19:8] mb_x
// bit[7:6]  i_pred_ref_idx_L
// bit[5:4]  i_pred_ref_idx_UL
// bit[3:2]  i_pred_ref_idx_U
// bit[1:0]  i_pred_ref_idx_UR
#define HCODEC_QDCT_TOP_CONTROL                    ((0x1f1f  << 2) + 0xfe320000)
// bit[31:0] top_base_addr - DDR Memory start address for save top Pixel
#define HCODEC_QDCT_TOP_BASE_MEM                   ((0x1f20  << 2) + 0xfe320000)
// bit 15:13 Reserved
// bit 12    A_urgent  // default : 0
// bit 11:6  A_brst_num // default : 0x3f
// bit 5:0   A_id  // default : 0x22
#define HCODEC_QDCT_TOP_MEM_CTL                    ((0x1f21  << 2) + 0xfe320000)
// bit [11:0] top_wrrsp_count
#define HCODEC_QDCT_TOP_WRRSP                      ((0x1f22  << 2) + 0xfe320000)
// Bit[3:0] qdct_dbg_idx
#define HCODEC_QDCT_DBG_IDX                        ((0x1f23  << 2) + 0xfe320000)
// Read Only
#define HCODEC_QDCT_DBG_READ                       ((0x1f24  << 2) + 0xfe320000)
// [19:18] RW jdct_inflow_ctrl. JPEG DCT input flow control.                                Default 0.
//            0=No halt;
//            1=DCT halts request at end of each 8x8 block;
//            2=DCT halts request at end of each MCU.
// [17:16] RW jpeg_coeff_last_sel.                                                          Default 0.
//            Select at which point to finish processing, give update to AmRISC so it can control the next step.
//            0=Mark last coeff at the end of an 8x8 block;
//            1=Mark at the end of an MCU;
//            2=Mark at the end of a scan.
// [   15] RW jpeg_quant_sel_comp2. 0=Comp2 select Quantization table 0; 1=Select table 1.  Default 0.
// [   14] RW jpeg_v_factor_comp2. Component 2's vertical sampling factor.                  Default 0.
// [   13] RW jpeg_h_factor_comp2. Component 2's horizontal sampling factor.                Default 0.
// [   12] RW jpeg_comp2_en. Set 1 if the scan will include component 2 (Cr).               Default 0.
// [   11] RW jpeg_quant_sel_comp1. 0=Comp1 select Quantization table 0; 1=Select table 1.  Default 0.
// [   10] RW jpeg_v_factor_comp1. Component 1's vertical sampling factor.                  Default 0.
// [    9] RW jpeg_h_factor_comp1. Component 1's horizontal sampling factor.                Default 0.
// [    8] RW jpeg_comp1_en. Set 1 if the scan will include component 1 (Cb).               Default 0.
// [    7] RW jpeg_quant_sel_comp0. 0=Comp0 select Quantization table 0; 1=Select table 1.  Default 0.
// [    6] RW jpeg_v_factor_comp0. Component 0's vertical sampling factor.                  Default 0.
// [    5] RW jpeg_h_factor_comp0. Component 0's horizontal sampling factor.                Default 0.
// [    4] RW jpeg_comp0_en. Set 1 if the scan will include component 0 (Y).                Default 0.
// [ 3: 1] RW jdct_intr_sel. JPEG DCT interrupt select.                                     Default 0.
//            0=Disable intr;
//            1=Intr at end of each 8x8 block of DCT input;
//            2=Intr at end of each MCU of DCT input;
//            3=Intr at end of a scan of DCT input;
//            4=Intr at end of each 8x8 block of DCT output;
//            5=Intr at end of each MCU of DCT output;
//            6=Intr at end of a scan of DCT output.
// [    0] RW jpeg_en. 0=Disable JPEG QDCT; 1=Enable JPEG QDCT.                             Default 0.
#define HCODEC_QDCT_JPEG_CTRL                      ((0x1f25  << 2) + 0xfe320000)
// [29:16] RW jpeg_x_end.   Picture X end.      Default 0.
// [13: 0] RW jpeg_x_start. Picture X start.    Default 0.
#define HCODEC_QDCT_JPEG_X_START_END               ((0x1f26  << 2) + 0xfe320000)
// [29:16] RW jpeg_y_end.   Picture Y end.      Default 0.
// [13: 0] RW jpeg_y_start. Picture Y start.    Default 0.
#define HCODEC_QDCT_JPEG_Y_START_END               ((0x1f27  << 2) + 0xfe320000)
// [    8] RW JPEG QUANT table access mode. 0=Write; 1=Read.    Default 1.
// [ 5: 0] RW JPEG QUANT table addr.                            Default 0.
#define HCODEC_QDCT_JPEG_QUANT_ADDR                ((0x1f28  << 2) + 0xfe320000)
// [31: 0] RW JPEG QUANT table data.
#define HCODEC_QDCT_JPEG_QUANT_DATA                ((0x1f29  << 2) + 0xfe320000)
// [    1] W  resume_jdct.
//            Write 1 to this bit will resume JPEG input engine when previously
//            it is halted by QDCT_JPEG_CTRL.jdct_inflow_ctrl.
// [    0] W  jpeg_sof.
//            Write 1 to this bit will start JPEG input engine.
#define HCODEC_QDCT_JPEG_SOF_RESUME                ((0x1f2a  << 2) + 0xfe320000)
// [31:30] R  dct_st.       jdct_ctrl state. 0=IDLE; 1=WAIT; 2=DCT_REQ.
// [29:28] R  mfdin_comp.   Current component at pixel request to MFDIN.
// [27:14] R  mfdin_y.      Current Y at pixel request to MFDIN.
// [13: 0] R  mfdin_x.      Current X at pixel request to MFDIN.
#define HCODEC_QDCT_JPEG_DCT_STATUS0               ((0x1f2b  << 2) + 0xfe320000)
// [15:12] R  JPEG Quant read MEM select.
// [11: 8] R  JPEG DCT2 write MEM select.
// [ 7: 4] R  JPEG DCT2 read MEM select.
// [ 3: 0] R  JPEG DCT1 write MEM select.
#define HCODEC_QDCT_JPEG_DCT_STATUS1               ((0x1f2c  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff1.  Default 13'h1D90; // 7568 = 4096 * sqrt(2) * (cos(Pi/8) + sin(Pi/8)) // 7569
// [12: 0] RW jdct_coeff0.  Default 13'h16A1; // 5793 = 4096 * sqrt(2)
#define HCODEC_QDCT_JPEG_DCT_COEFF01               ((0x1f2d  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff3.  Default 13'h0C3F; // 3135 = 4096 * sqrt(2) * (cos(Pi/8) - sin(Pi/8))
// [12: 0] RW jdct_coeff2.  Default 13'h08A9; // 2217 = 4096 * sqrt(2) * sin(Pi/8) // 2215
#define HCODEC_QDCT_JPEG_DCT_COEFF23               ((0x1f2e  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff5.  Default 13'h046A; // 1130 = 4096 * (cos(3Pi/16) - sin(3Pi/16))
// [12: 0] RW jdct_coeff4.  Default 13'h1631; // 5681 = 4096 * (cos(3Pi/16) + sin(3Pi/16)) // 5682
#define HCODEC_QDCT_JPEG_DCT_COEFF45               ((0x1f2f  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff7.  Default 13'h0C92; // 3218 = 4096 * (cos(Pi/16) - sin(Pi/16))
// [12: 0] RW jdct_coeff6.  Default 13'h12D0; // 4816 = 4096 * (cos(Pi/16) + sin(Pi/16))
#define HCODEC_QDCT_JPEG_DCT_COEFF67               ((0x1f30  << 2) + 0xfe320000)
// [28:16] RW jdct_coeff9.  Default 13'h0FB1; // 4017 = 4096 * cos(Pi/16)
// [12: 0] RW jdct_coeff8.  Default 13'h0D4E; // 3406 = 4096 * cos(3Pi/16)
#define HCODEC_QDCT_JPEG_DCT_COEFF89               ((0x1f31  << 2) + 0xfe320000)
#define HCODEC_QDCT_I_PRED_REF_WR_IDX              ((0x1f32  << 2) + 0xfe320000)
#define HCODEC_QDCT_I_PRED_REF_WR_DATA             ((0x1f33  << 2) + 0xfe320000)
// bit[29]  mb_info_latch_no_I16_pred_mode
// bit[28]  ie_dma_mbxy_use_i_pred
// bit[27]  ie_dma_read_write_use_ip_idx
// bit[26]  ie_start_use_top_dma_count
// bit[25]  i_pred_top_dma_rd_mbbot
// bit[24]  i_pred_top_dma_wr_disable
// bit[23]  i_pred_mix
// bit[22]  me_ab_rd_when_intra_in_p
// bit[21]  force_mb_skip_run_when_intra
// bit[20]  mc_out_mixed_type
// bit[19]  ie_start_when_quant_not_full
// bit[18]  mb_info_state_mix
// bit[17]  mb_type_use_mix_result
// bit[16]  me_cb_ie_read_enable
// bit[15]  ie_cur_data_from_me
// bit[14]  rem_per_use_table
// bit[13]  q_latch_int_enable
// bit[12]  q_use_table
// bit[11]  q_start_wait
// bit[10]  LUMA_16_LEFT_use_cur
// bit[9]   DC_16_LEFT_SUM_use_cur
// bit[8]   c_ref_ie_sel_cur
// bit[7]   c_ipred_perfect_mode
// bit[6]   ref_ie_ul_sel 0-old, 1-use next_set
// bit[5]   mb_type_use_ie_result
// bit[4]   detect_I16_from_I4
// bit[3]   ie_not_wait_ref_busy
// bit[2]   ie_I16_enable
// bit[1:0] ie_done_sel (0, 1, 2, -1)
#define HCODEC_QDCT_ADV_CONFIG                     ((0x1f34  << 2) + 0xfe320000)
// bit [31:16] I16x16_weight
// bit [15:0]  I4x4_weight
#define HCODEC_IE_WEIGHT                           ((0x1f35  << 2) + 0xfe320000)
// bit [31]  reserved
// bit [30] q_I16MB
// bit [29]  reserved
// bit [28]  reserved
// bit [27:23] quant_table_addr I4MB:[0,7], I16MB:[8:15], INTER:[16:23], Reserved:[24:31]
// bit [22]    quant_table_addr_update(when notupdate_rem_per) (read is arb_result : q_intra)
// bit [21:19] quant_rem_c
// bit [18:16] quant_rem_y
// bit [15:12] quant_per_c
// bit [11:8]  quant_per_y
// bit [7:2] quant
// bit [1] update_rem_per
// bit [0] clear_wait_status
#define HCODEC_Q_QUANT_CONTROL                     ((0x1f36  << 2) + 0xfe320000)
#define HCODEC_MBBOT_EVEN_ADDR                     ((0x1f37  << 2) + 0xfe320000)
#define HCODEC_MBBOT_ODD_ADDR                      ((0x1f38  << 2) + 0xfe320000)
// bit [29:24] quant_table_data_3
// bit [21:16] quant_table_data_2
// bit [13:8]  quant_table_data_1
// bit [5:0]   quant_table_data_0
#define HCODEC_QUANT_TABLE_DATA                    ((0x1f39  << 2) + 0xfe320000)
// bit [31:16] ie_sad_offset_I16
// bit [15:0] ie_sad_offset_I4
#define HCODEC_SAD_CONTROL_0                       ((0x1f3a  << 2) + 0xfe320000)
// bit [31]     sad_soft_reset
// bit [30:27]  reserved
// bit [26:24]  ie_sad_shift_I16
// bit [22:20]  ie_sad_shift_I4
// bit [18:16]  me_sad_shift_INTER
// bit [15:0]   me_sad_offset_INTER
#define HCODEC_SAD_CONTROL_1                       ((0x1f3b  << 2) + 0xfe320000)
// bit [31]     vlc_quant_rd_ptr
// bit [30]     vlc_quant_rd_ptr_update
// bit [29]     vlc_quant_wr_ptr
// bit [28]     vlc_quant_wr_ptr_update
// bit [27:26]  reserved
// bit [25:19]  vlc_delta_quant_1
// bit [18:13]  vlc_quant_1
// bit [12:6]   vlc_delta_quant_0
// bit [5:0]    vlc_quant_0
#define HCODEC_QDCT_VLC_QUANT_CTL_0                ((0x1f3c  << 2) + 0xfe320000)
// bit [31:30]  me_sad_rd_idx
// bit [29]     me_sad_rd_idx_update
// bit [28:27]  me_sad_wr_idx
// bit [26]     me_sad_wr_idx_update
// bit [25:24]  ie_sad_rd_idx
// bit [23]     ie_sad_rd_idx_update
// bit [22:21]  ie_sad_wr_idx
// bit [20]     ie_sad_wr_idx_update
// bit [19:12]  Reserved
// bit [11:6]   vlc_max_delta_q_neg
// bit [5:0]    vlc_max_delta_q_pos
#define HCODEC_QDCT_VLC_QUANT_CTL_1                ((0x1f3d  << 2) + 0xfe320000)
// bit[4] jdct_int
// bit[3] quant_latch
// bit[2] me_done
// bit[1] ie_start
// bit[0] i_pred_start
#define HCODEC_QDCT_INT_STATUS                     ((0x1f3e  << 2) + 0xfe320000)
// bit[3]   mix_i_pred_wait_left_en
// bit[2:0] mc_pending_mb_count
#define HCODEC_QDCT_MIX_I_PRED_STATUS              ((0x1f3f  << 2) + 0xfe320000)
// IE/ME share same cbus_base as QDCT
//
// bit[31]  active_ur_block
// bit[30]  active_ul_block
// bit[21]  disable_HENC_V_PRED_16
// bit[20]  disable_HENC_H_PRED_16
// bit[19]  disable_HENC_DC_PRED_16
// bit[18]  disable_HENC_HENC_HOR_UP_PRED
// bit[17]  disable_HENC_VERT_LEFT_PRED
// bit[16]  disable_HENC_HENC_HOR_DOWN_PRED
// bit[15]  disable_HENC_VERT_RIGHT_PRED
// bit[14]  disable_HENC_DIAG_DOWN_RIGHT_PRED
// bit[13]  disable_HENC_DIAG_DOWN_LEFT_PRED
// bit[12]  disable_HENC_DC_PRED
// bit[11]  disable_HENC_HOR_PRED
// bit[10]  disable_HENC_VERT_PRED
// bit[9]   ie_c_wait_ie_pause
// bit[8:4] max_ie_result_buff_count
// bit[3]   ie_wait_for_ie_result  // use for (max_ie_result_buff_count == 0) to wait every block
// bit[2]   reserved
// bit[1]   ie_enable
// bit[0]   ie_soft_reset
#define HCODEC_IE_CONTROL                          ((0x1f40  << 2) + 0xfe320000)
// bit[31:12] Reserved
// bit[11:0]  mb_y
#define HCODEC_IE_MB_POSITION                      ((0x1f41  << 2) + 0xfe320000)
// bit[31:16] me_skip_run
// bit[15:8]  reserved
// bit [7:4]  me_b8_mode
// bit [3:0]  ie_me_mb_type
#define HCODEC_IE_ME_MB_INFO                       ((0x1f42  << 2) + 0xfe320000)
// bit[3]   ie_result_buff_enable
// bit[2]   ie_result_buff_soft_reset
// bit[1]   sad_enable
// bit[0]   ie_sad_soft_reset
#define HCODEC_SAD_CONTROL                         ((0x1f43  << 2) + 0xfe320000)
// bit[31:16] - ie_result_buff_count - read only
// bit[14:12] -current_ie_result (pred_mode) - read only
// bit[11]  top_control_data_buff_wr_ptr - rd/wr
// bit[10]  top_control_data_buff_rd_ptr - rd/wr
// bit[9:5] ie_result_buff_wr_ptr        - rd/wr
// bit[4:0] ie_result_buff_rd_ptr        - rd/wr
#define HCODEC_IE_RESULT_BUFFER                    ((0x1f44  << 2) + 0xfe320000)
// bit[63:0] ie_i4_pred_mode
#define HCODEC_IE_I4_PRED_MODE_HI                  ((0x1f45  << 2) + 0xfe320000)
#define HCODEC_IE_I4_PRED_MODE_LO                  ((0x1f46  << 2) + 0xfe320000)
// bit [31:9] reserved
// bit [8:4] i_pred_block_number
// bit [3:0] ie_c_pred_mode
#define HCODEC_IE_C_PRED_MODE                      ((0x1f47  << 2) + 0xfe320000)
// 31:16 - Left, 0-select ie_pixel, 1-select mc_data_out
// 15:0  - Top,  0-select ie_pixel, 1-select mc_data_out
#define HCODEC_IE_CUR_REF_SEL                      ((0x1f48  << 2) + 0xfe320000)
// bit[31]  enable_f_skip_1_step_3
// bit[30]  enable_f_skip_1_step_2
// bit[29]  enable_f_skip_1_step_1
// bit[28]  step_3_enable
// bit[27]  step_2_sub_pixel
// bit[26]  always_f_skip_step_3
// bit[25]  always_f_skip_step_2
// bit[24]  always_f_skip_step_1
// bit[23]  half_pixel_only
// bit[22:13] reserved
// bit[12]  adv_mv_enable
// bit[11]  sad_short_valid
// bit[10:9] mv_flexible_ctl 00:0x40, 01:0x80, 10:0xc0, 11 : 0x100
// bit[8]   no_md_ab_rd
// bit[7]   use_dct_state
// bit[6]   enable_free_clk_me_ctl
// bit[5]   enable_free_clk_me_ab
// bit[4]   enable_free_clk_me_cb
// bit[3]   reserved
// bit[2]   me_done_int_enable
// bit[1]   me_enable
// bit[0]   me_soft_reset
#define HCODEC_ME_CONTROL                          ((0x1f49  << 2) + 0xfe320000)
// bit[31:28] Reserved
// bit[27:16] me_start_mby
// bit[15:12] Reserved
// bit[11:0]  me_start_mbx
#define HCODEC_ME_START_POSITION                   ((0x1f4a  << 2) + 0xfe320000)
// bit [31:28] me_status - Read only
// bit [27:24] me_cb_status  // current buffer
// bit [23:20] me_ab_status  // anc buffer
// bit [19]    Reserved
// bit [18:16] me_ab_wr_ptr  // read only
// bit [15:4]  me_last_mbx
// bit [3:1]   me_ab_rd_ptr  // read only
// bit [0]     me_action
#define HCODEC_ME_STATUS                           ((0x1f4b  << 2) + 0xfe320000)
// all Read-only
// bit [31:28] Reserved
// bit [27:16] me_ab_mbx
// bit [15:14] me_cb_wr_ptr
// bit [13:12] me_cb_rd_ptr
// bit [11:0]  me_cb_mbx
#define HCODEC_ME_DEBUG                            ((0x1f4c  << 2) + 0xfe320000)
// bit[29:24] step_3_skip_line
// bit[23:18] step_2_skip_line
// bit[17:12] step_1_skip_line
// bit[11:6]  step_0_skip_line
// bit[5:0]   read_skip_line
#define HCODEC_ME_SKIP_LINE                        ((0x1f4d  << 2) + 0xfe320000)
// bit 15:13 Reserved
// bit 12    A_urgent  // default : 0
// bit 11:6  A_brst_num // default : 0x3f
// bit 5:0   A_id  // default : 0x23
#define HCODEC_ME_AB_MEM_CTL                       ((0x1f4e  << 2) + 0xfe320000)
// bit[31:24] anc_pic_canvas
// bit[23:12] max_me_mby_num
// bit[11:0]  max_me_mbx_num
#define HCODEC_ME_PIC_INFO                         ((0x1f4f  << 2) + 0xfe320000)
// bit [23:12] me_sad_enough_1
// bit [11:0]  me_sad_enough_0
#define HCODEC_ME_SAD_ENOUGH_01                    ((0x1f50  << 2) + 0xfe320000)
// bit [25:12] adv_mv_8x8_enough
// bit [11:0]  me_sad_enough_2
#define HCODEC_ME_SAD_ENOUGH_23                    ((0x1f51  << 2) + 0xfe320000)
// bit [21:10] me_step0_big_sad
// bit [9:5] me_step0_close_mv_y
// bit [4:0] me_step0_close_mv_x
#define HCODEC_ME_STEP0_CLOSE_MV                   ((0x1f52  << 2) + 0xfe320000)
// bit[31:24] force_skip_sad_3
// bit[23:16] force_skip_sad_2
// bit[15:08] force_skip_sad_1
// bit[07:00] force_skip_sad_0
#define HCODEC_ME_F_SKIP_SAD                       ((0x1f53  << 2) + 0xfe320000)
// bit[31:24] force_skip_weight_3
// bit[23:16] force_skip_weight_2
// bit[15:08] force_skip_weight_1
// bit[07:00] force_skip_weight_0
#define HCODEC_ME_F_SKIP_WEIGHT                    ((0x1f54  << 2) + 0xfe320000)
// Merge when (
//              (flex & me_merge_flex_en) |
//              (big_sad & me_merge_sad_en)|
//              ((~me_merge_flex_en)&(~me_merge_sad_en))
//            ) &
//            ( small_mv_diff |(~me_merge_small_mv_en))
//            & (me_merge_flex_en | me_merge_sad_en | me_merge_small_mv_en)
// bit[31]   me_merge_mv_en_16
// bit[30]   me_merge_small_mv_en_16
// bit[29]   me_merge_flex_en_16
// bit[28]   me_merge_sad_en_16
// bit[27]   me_merge_mv_en_8
// bit[26]   me_merge_small_mv_en_8
// bit[25]   me_merge_flex_en_8
// bit[24]   me_merge_sad_en_8
// bit[23:18] me_merge_mv_diff_16
// bit[17:12] me_merge_mv_diff_8
// bit[11:0] me_merge_min_sad
#define HCODEC_ME_MV_MERGE_CTL                     ((0x1f55  << 2) + 0xfe320000)
// bit[31:24] mv_step_weight_1
// bit[23:16] mv_pre_weight_1
// bit [15:0] mv_step_weight_0
// bit[7:0]   mv_pre_weight_0
#define HCODEC_ME_MV_WEIGHT_01                     ((0x1f56  << 2) + 0xfe320000)
// bit[31:24] mv_step_weight_3 (mv_step_weight_1_2nd)
// bit[23:16] mv_pre_weight_3 (mv_pre_weight_1_2nd)
// bit[15:8]  mv_step_weight_2
// bit[7:0]   mv_pre_weight_2
#define HCODEC_ME_MV_WEIGHT_23                     ((0x1f57  << 2) + 0xfe320000)
// bit[31:24] me_sad_range_inc_3
// bit[23:16] me_sad_range_inc_2
// bit[15:8] me_sad_range_inc_1
// bit[7:0] me_sad_range_inc_0
#define HCODEC_ME_SAD_RANGE_INC                    ((0x1f58  << 2) + 0xfe320000)
// bit[31:19]  reserved
// bit[18]     sub_relative_any_1_en
// bit[17]     sub_relative_any_2_en
// bit[16]     sub_relative_any_3_en
// bit[15]     sub_relative_any_4_en
// bit[14]     sub_relative_any_h_en
// bit[13]     sub_make_non_flex_fix
// bit[12]     sub_make_big_non_flex_fix
// bit[11:8]   sub_normal_mv_diff_16
// bit[7:4]    sub_normal_mv_diff_8
// bit[3:2]    Reserved
// bit[1]      sub_merge_enable_16
// bit[0]      sub_merge_enable_8
#define HCODEC_ME_SUB_MERGE_CTL                    ((0x1f59  << 2) + 0xfe320000)
// bit[31:28]  sub_ref_mv_diff_near
// bit[27:24]  sub_ref_mv_diff_near_flex
// bit[23:20]  sub_ref_mv_diff
// bit[19:16]  sub_ref_mv_diff_flex
// bit[15:8]   sub_ref_mv_near_weight
// bit[7:0]    sub_ref_mv_weight
#define HCODEC_ME_SUB_REF_MV_CTL                   ((0x1f5a  << 2) + 0xfe320000)
// bit[31:24]  sub_weight_max_sad
// bit[23:16]  sub_any_range_sad
// bit[15:8]   sub_any_min_sad
// bit[7:0]    sub_any_max_sad
#define HCODEC_ME_SUB_ANY_WEIGHT_SAD               ((0x1f5b  << 2) + 0xfe320000)
// bit[31:24]  sub_fix_sad
// bit[23:16]  sub_fix_diff_sad
// bit[15:8]   sub_sad_flex_adj
// bit[7:0]    sub_big_non_flex_fix_sad
#define HCODEC_ME_SUB_FIX_SAD                      ((0x1f5c  << 2) + 0xfe320000)
// bit[31:24]  sub_fix_min_sad
// bit[23:16]  sub_fix_min_diff_sad
// bit[15:8]   sub_fix_min_sad_2
// bit[7:0]    sub_fix_min_diff_sad_2
#define HCODEC_ME_SUB_FIX_MIN_SAD                  ((0x1f5d  << 2) + 0xfe320000)
// bit[31:24]  sub_snap_to_ref_max_sad
// bit[23]     sub_snap_to_ref_non_flex
// bit[22:16]  sub_snap_to_ref_mv_diff
// bit[15:4]   sub_glitch_mv_sad
// bit[3:0]    sub_glitch_mv_diff
#define HCODEC_ME_SUB_SNAP_GLITCH                  ((0x1f5e  << 2) + 0xfe320000)
// bit[31:20]  sad_act_limit
// bit[19:8]   s_a_any_sad
// bit[7]      Reserved
// bit[6:5]    sub_merge_method
// bit[4]      use_sub_act_result
// bit[3]      s_a_rnd
// bit[2]      Reserved
// bit[1]      sub_act_en_16
// bit[0]      sub_act_en
#define HCODEC_ME_SUB_ACT_CTL                      ((0x1f5f  << 2) + 0xfe320000)
// bit[31:16]  reserved
// bit[15:0]   me_weight
#define HCODEC_ME_WEIGHT                           ((0x1f60  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_0
// bit[21]  ie_sad_ready_0
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_0
// bit[15:0] me_sad_0
#define HCODEC_ME_SAD_0                            ((0x1f61  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_1
// bit[21]  me_sad_ready_1
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_1
// bit[15:0] me_sad_1
#define HCODEC_ME_SAD_1                            ((0x1f62  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_2
// bit[21]  me_sad_ready_2
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_2
// bit[15:0] me_sad_2
#define HCODEC_ME_SAD_2                            ((0x1f63  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] me_quant_3
// bit[21]  me_sad_ready_3
// bit[20:18]  Reserved
// bit[17:16]  me_sad_mv_type_3
// bit[15:0] me_sad_3
#define HCODEC_ME_SAD_3                            ((0x1f64  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_0
// bit[21]  ie_sad_ready_0
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_0
#define HCODEC_IE_SAD_0                            ((0x1f65  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_1
// bit[21]  ie_sad_ready_1
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_1
#define HCODEC_IE_SAD_1                            ((0x1f66  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_2
// bit[21]  ie_sad_ready_2
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_2
#define HCODEC_IE_SAD_2                            ((0x1f67  << 2) + 0xfe320000)
// bit[31]  ready_update
// bit[30]  data_update
// bit[29:28] reserved
// bit[27:22] ie_quant_3
// bit[21]  ie_sad_ready_3
// bit[20]   I4/I16 (0-I4MB, 1-I16MB)
// bit[19:0] ie_sad_3
#define HCODEC_IE_SAD_3                            ((0x1f68  << 2) + 0xfe320000)
// bit[31]   enable_large_diff_16x8
// bit[30]   enable_large_diff_8x16
// bit[29:16] adv_mv_8x8_weight
// bit[15:14] reserved
// bit[13:0] adv_mv_4x4x4_weight
#define HCODEC_ADV_MV_CTL0                         ((0x1f69  << 2) + 0xfe320000)
// bit[31:16] adv_mv_16x16_weight
// bit[15]   enable_large_diff_16x16
// bit[14:0] adv_mv_16_8_weight
#define HCODEC_ADV_MV_CTL1                         ((0x1f6a  << 2) + 0xfe320000)
#define HCODEC_ADV_MV_CTL2                         ((0x1f6b  << 2) + 0xfe320000)
// bit[31]    v3_skip_enable
// bit[30]    v3_step_1_weight_enable // for step1, will only use pre_weight for block0, only step_weight for block 1,2,3
// bit[29]    v3_l2_skip_only_use_l2_sad // set to 1 may allow l1 maybe not skip
// bit[28]    v3_mv_sad_weight_enable
// bit[27]    v3_ipred_type_enable
// bit[25:12] force_skip_sad_1
// bit[11:0]  force_skip_sad_0
#define HCODEC_V3_SKIP_CONTROL                     ((0x1f6c  << 2) + 0xfe320000)
// bit[18:16] top_ipred_type_count
// bit[15:14] Reserved
// bit[13:12] top_ipred_type_rd_idx
// bit[11:10] top_ipred_type_wr_idx
// bit[9]   left_ipred_type_ready
// bit[8]   top_ipred_type_ready
// bit[7:6] left_mv_idx
// bit[5:4] top_mv_idx
// bit[3] - left_mv_ready
// bit[2:0] top_mv_ready
#define HCODEC_V3_TOP_LEFT_CTL                     ((0x1f6d  << 2) + 0xfe320000)
#define HCODEC_V3_TOP_MV                           ((0x1f6e  << 2) + 0xfe320000)
#define HCODEC_V3_LEFT_MV                          ((0x1f6f  << 2) + 0xfe320000)
// bit[31:30] reserved
// bit[29:16] v3_skip_weight_1
// bit[15:12] reserved
// bit[11:0]  v3_skip_weight_0
#define HCODEC_V3_SKIP_WEIGHT                      ((0x1f70  << 2) + 0xfe320000)
// bit[31:28] reserved
// bit[27:16] v3_l1_f_skip_max_sad
// bit[15:12] reserved
// bit[11:0]  v3_l1_skip_max_sad
#define HCODEC_V3_L1_SKIP_MAX_SAD                  ((0x1f71  << 2) + 0xfe320000)
// bit[31:16] force_skip_sad_2
// bit[15:0]  v3_skip_weight_2
#define HCODEC_V3_L2_SKIP_WEIGHT                   ((0x1f72  << 2) + 0xfe320000)
// bit[21:16] v3_mv_sad_table_addr 0-15 table_step_0
// bit[11:0]  v3_mv_sad
#define HCODEC_V3_MV_SAD_TABLE                     ((0x1f73  << 2) + 0xfe320000)
// [31:16] v3_ie_f_zero_sad_i16
// [15:0]  v3_ie_f_zero_sad_i4
#define HCODEC_V3_F_ZERO_CTL_0                     ((0x1f74  << 2) + 0xfe320000)
// [25]    v3_no_ver_when_top_zero_en
// [24]    v3_no_hor_when_left_zero_en
// [23:16] v3_max_I16_H_num    // 0 means no break
// [15:0]  v3_me_f_zero_sad
#define HCODEC_V3_F_ZERO_CTL_1                     ((0x1f75  << 2) + 0xfe320000)
#define HCODEC_V3_TOP_INTRA_INFO                   ((0x1f76  << 2) + 0xfe320000)
#define HCODEC_V3_LEFT_INTRA_INFO                  ((0x1f77  << 2) + 0xfe320000)
// [31:24]  C_ipred_weight_H
// [23:16]  C_ipred_weight_V
// [15:8]   I4_ipred_weight_else
// [7:0]    I4_ipred_weight_most
#define HCODEC_V3_IPRED_TYPE_WEIGHT_0              ((0x1f78  << 2) + 0xfe320000)
// [31:24]  I16_ipred_weight_DC
// [23:16]  I16_ipred_weight_H
// [15:8]   I16_ipred_weight_V
// [7:0]    C_ipred_weight_DC
#define HCODEC_V3_IPRED_TYPE_WEIGHT_1              ((0x1f79  << 2) + 0xfe320000)
// [31:16]  v3_left_small_max_me_sad
// [15:0]   v3_left_small_max_ie_sad
#define HCODEC_V3_LEFT_SMALL_MAX_SAD               ((0x1f7a  << 2) + 0xfe320000)
// (qr==7) & (qp==15) means force zero block
// [31:26]  v4_force_q_r_intra
// [25:20]  v4_force_q_r_inter
// [19]     v4_force_q_y_enable
// [18:16]  v4_force_qr_y
// [15:12]  v4_force_qp_y
// [11:0]   v4_force_skip_sad
#define HCODEC_V4_FORCE_SKIP_CFG                   ((0x1f7b  << 2) + 0xfe320000)
// v5 Complexity // Y(256 pixel per MB) and C(128 pixel per MB)
// For every 4x4 block, calculate average and Add abs(pixel-average) together
// bit[31:16] v5_diff_sum_C
// bit[15:0]  v5_diff_sum_Y
#define HCODEC_V5_MB_DIFF_SUM                      ((0x1f7c  << 2) + 0xfe320000)
// bit[31:24] v5_small_diff_cnt_C
// bit[23:16] v5_small_diff_C
// bit[15:8]  v5_small_diff_cnt_Y
// bit[7:0]   v5_small_diff_Y
#define HCODEC_V5_SMALL_DIFF_CNT                   ((0x1f7d  << 2) + 0xfe320000)
// bit[31:29] Reserved
// bit[28:24] v5_simple_block_cnt // 0 -15 Y 16-23 C
// bit[23:20] v5_simple_pixel_cnt
// bit[19:18] v5_simple_dq_wr_ptr
// bit[17:16] v5_simple_dq_rd_ptr
// bit[15:12] v5_simple_dq (Read Only)
// bit[11:8]  v5_simple_me_weight(Read Only)
// bit[7] v5_use_small_diff_cnt
// bit[6] v5_simple_mb_inter_all_en
// bit[5] v5_simple_mb_inter_8x8_en
// bit[4] v5_simple_mb_inter_16_8_en
// bit[3] v5_simple_mb_inter_16x16_en
// bit[2] v5_simple_mb_intra_en
// bit[1] v5_simple_mb_C_en
// bit[0] v5_simple_mb_Y_en
#define HCODEC_V5_SIMPLE_MB_CTL                    ((0x1f7e  << 2) + 0xfe320000)
// bit[31:28] v5_simple_dq_shift
// bit[27:24] v5_simple_dq_6(-7 to +7)
// bit[23:20] v5_simple_dq_5(-7 to +7)
// bit[19:16] v5_simple_dq_4(-7 to +7)
// bit[15:12] v5_simple_dq_3(-7 to +7)
// bit[11:08] v5_simple_dq_2(-7 to +7)
// bit[07:04] v5_simple_dq_1(-7 to +7)
// bit[03:00] v5_simple_dq_0(-7 to +7)
#define HCODEC_V5_SIMPLE_MB_DQUANT                 ((0x1f7f  << 2) + 0xfe320000)
// bit[31:28] v5_simple_me_weight_shift
// bit[27:24] v5_simple_me_weight_6(-7 to +7)
// bit[23:20] v5_simple_me_weight_5(-7 to +7)
// bit[19:16] v5_simple_me_weight_4(-7 to +7)
// bit[15:12] v5_simple_me_weight_3(-7 to +7)
// bit[11:08] v5_simple_me_weight_2(-7 to +7)
// bit[07:04] v5_simple_me_weight_1(-7 to +7)
// bit[03:00] v5_simple_me_weight_0(-7 to +7)
#define HCODEC_V5_SIMPLE_MB_ME_WEIGHT              ((0x1f80  << 2) + 0xfe320000)
//
// Closing file:  qdct_regs.h
//

#endif // DOS_REGISTER_H

