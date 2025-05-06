// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <asm/amlogic/arch/timing.h>
#include <asm/amlogic/arch/ddr_define.h>

//bit 6 adc_channel bit 0-5 adc value,chan 3 value 8 is layer 2
#define DDR_ID_ACS_ADC   ((3 << 6) | (8))

#define DDR_RESV_CHECK_ID_ENABLE  0Xfe
#define SAR_ADC_DDR_ID_BASE   0
#define SAR_ADC_DDR_ID_STEP   80
#define DDR_TIMMING_OFFSET(X)  \
	(unsigned int)(unsigned long)(&(((ddr_set_ps0_only_t *)(0))->X))
#define DDR_TIMMING_OFFSET_SIZE(X) sizeof(((ddr_set_ps0_only_t *)(0))->X)
#define DDR_TIMMING_TUNE_TIMMING0(DDR_ID, PARA, VALUE)  \
	{ DDR_ID, DDR_TIMMING_OFFSET(PARA), \
	VALUE, DDR_TIMMING_OFFSET_SIZE(PARA), 0, DDR_RESV_CHECK_ID_ENABLE }
#define DDR_TIMMING_TUNE_TIMMING1(DDR_ID, PARA, VALUE) \
	{ DDR_ID, sizeof(((ddr_set_ps0_only_t) + DDR_TIMMING_OFFSET(PARA), \
	VALUE, DDR_TIMMING_OFFSET_SIZE(PARA), 0, DDR_RESV_CHECK_ID_ENABLE }

//bit24-31 define ID and size
#define DDR_ID_FROM_EFUSE  (0Xff << 24)
#define DDR_ID_FROM_ADC  (0Xfeu << 24)
#define DDR_ID_FROM_GPIO_CONFIG1  (0Xfd << 24)
#define DDR_ID_START_MASK  (0XFFDDCCBB)

#define DDR_ADC_CH0  (0X0 << 6)
#define DDR_ADC_CH1  (0X1 << 6)
#define DDR_ADC_CH2  (0X2 << 6)
#define DDR_ADC_CH3  (0X3 << 6)

#define DDR_ADC_VALUE0  (0X0 << 0)
#define DDR_ADC_VALUE1  (0X1 << 0)
#define DDR_ADC_VALUE2  (0X2 << 0)
#define DDR_ADC_VALUE3  (0X3 << 0)
#define DDR_ADC_VALUE4  (0X4 << 0)
#define DDR_ADC_VALUE5  (0X5 << 0)
#define DDR_ADC_VALUE6  (0X6 << 0)
#define DDR_ADC_VALUE7  (0X7 << 0)
#define DDR_ADC_VALUE8  (0X8 << 0)
#define DDR_ADC_VALUE9  (0X9 << 0)
#define DDR_ADC_VALUE10  (0Xa << 0)
#define DDR_ADC_VALUE11  (0Xb << 0)
#define DDR_ADC_VALUE12  (0Xc << 0)
#define DDR_ADC_VALUE13 (0Xd << 0)
#define DDR_ADC_VALUE14  (0Xe << 0)
#define DDR_ADC_VALUE15  (0Xf << 0)

typedef struct ddr_para_data {
	/*bit0-23 ddr_id value,bit 24-31 ddr_id source,
	 * 0xfe source from adc, 0xfd source from gpio_default_config
	 */
	//start from    DDR_ID_START_MASK,ddr_id;

    //bit 0-15 parameter offset value,bit16-23 overrid size,bit24-31 mux ddr_id source
	//reg_offset
	//unsigned int  reg_offset;
	//unsigned int  value;

	//bit0-15 only support data size =1byte or 2bytes,no support int value
	uint32_t value:16;  //bit0-15
	uint32_t reg_offset:12;	//bit16-27
	uint32_t data_size:4;	//bit28-31 if data size =15,then  will mean DDR_ID start

} ddr_para_data_t;

typedef struct ddr_para_data_start {
	uint32_t id_value:24;	//bit0-23  efuse id or ddr id
	//uint32_t      id_adc_ch : 2;//bit6-7
	uint32_t id_src_from:8;	//bit24-31 ddr id from adc or gpio
} ddr_para_data_start_t;

#define DDR_TIMMING_TUNE_TIMMING0_F(PARA, VALUE)  \
	(((DDR_TIMMING_OFFSET(PARA)) << 16) | ((DDR_TIMMING_OFFSET_SIZE(PARA)) << 28) | VALUE)
#define DDR_TIMMING_TUNE_TIMMING1_F(PARA, VALUE) \
	(((sizeof(ddr_set_ps0_only_t) + DDR_TIMMING_OFFSET(PARA)) << 16) | \
	((DDR_TIMMING_OFFSET_SIZE(PARA)) << 28) | VALUE)

#define DDR_TIMMING_TUNE_START(id_src_from, id_adc_ch, id_value) \
	(id_src_from | id_adc_ch | id_value)
#define DDR_TIMMING_TUNE_STRUCT_SIZE(a)  sizeof(a)

uint32_t __bl2_ddr_reg_data[] __attribute__ ((section(".ddr_2acs_data"))) = {
	DDR_TIMMING_TUNE_START(DDR_ID_FROM_ADC, DDR_ADC_CH1, DDR_ADC_VALUE1),
	//data start
	DDR_TIMMING_TUNE_TIMMING0_F(cfg_board_common_setting.Is2Ttiming, CONFIG_USE_DDR_2T_MODE),
};

//_ddr_para_2nd_setting
uint32_t __ddr_parameter_reg_index[] __attribute__ ((section(".ddr_2acs_index"))) = {
	DDR_ID_START_MASK,
	DDR_TIMMING_TUNE_STRUCT_SIZE(__bl2_ddr_reg_data),
	//0,
};

#define C3_DDR4_1RANK 1
//#define C3_DDR3_1RANK_16bit_T413 1

ddr_set_ps0_only_t __ddr_setting[] __attribute__ ((section(".ddr_param"))) = {
#ifdef C3_DDR4_1RANK
	{
	//timing_config,4layer 2pcs ddr4 rank0, aw419.
	.cfg_board_common_setting.timming_magic = 0,
	.cfg_board_common_setting.timming_max_valid_configs =
	 sizeof(__ddr_setting[0]) / sizeof(ddr_set_ps0_only_t),
	.cfg_board_common_setting.timming_struct_version = 0,
	.cfg_board_common_setting.timming_struct_org_size = sizeof(ddr_set_ps0_only_t),
	.cfg_board_common_setting.timming_struct_real_size = 0,
	.cfg_board_common_setting.fast_boot = { 0x1, 0, 0, 0},//{ 0, 0, (1 << 3) | (4)},
	.cfg_board_common_setting.ddr_func = DDR_FUNC | DDR_FUNC_ENABLE_DDR_ID |
		DDR_FUNC_CONFIG_DFE_FUNCTION,
	.cfg_board_common_setting.board_id = CONFIG_BOARD_ID_MASK,
	.cfg_board_common_setting.DramType = CONFIG_DDR_TYPE_DDR4,
	.cfg_board_common_setting.dram_rank_config = CONFIG_DDR0_32BIT_RANK0_CH0,
	.cfg_board_common_setting.DisabledDbyte = CONFIG_DISABLE_D32_D63,
	.cfg_board_common_setting.dram_cs0_base_add = 0,
	.cfg_board_common_setting.dram_cs1_base_add = 0,
	.cfg_board_common_setting.dram_cs0_size_MB = CONFIG_DDR0_SIZE_2048MB,
	.cfg_board_common_setting.dram_cs1_size_MB = CONFIG_DDR1_SIZE_0MB,
	.cfg_board_common_setting.dram_x4x8x16_mode = CONFIG_DRAM_MODE_X16,
	.cfg_board_common_setting.Is2Ttiming = CONFIG_USE_DDR_2T_MODE,
	.cfg_board_common_setting.log_level = LOG_LEVEL_BASIC,
	.cfg_board_common_setting.ddr_rdbi_wr_enable = DDR_WRITE_READ_DBI_DISABLE,

	//center_ssc_1000ppm,//SSC_DISABLE,(1 << 20) | (0 << 8) | (2 << 4) | 0,
	.cfg_board_common_setting.pll_ssc_mode = (1 << 20) | (1 << 8) | (2 << 4) | 0,
	.cfg_board_common_setting.org_tdqs2dq = 0,
	.cfg_board_common_setting.reserve1_test_function = {0},
	.cfg_board_common_setting.ddr_dmc_remap = DDR_DMC_REMAP_DDR4_32BIT,

	.cfg_board_common_setting.ac_pinmux = {
		0, 0, 0, 1, 2, 3,
		27, 10, 25, 5, 28, 11, 24,
		0, 26, 7, 4, 21, 2, 20, 8,
		13, 0, 0, 0, 0, 6, 12, 3, 0, 0, 9, 1, 23, 0
	},
	.cfg_board_common_setting.ddr_dqs_swap = 0,
	.cfg_board_common_setting.ddr_dq_remap = {
		0, 1, 2, 3, 4,  5, 6, 7,
		8,  9, 10, 11, 12, 13, 14, 15,
		16, 17, 18, 19, 20, 21, 22, 23,
		24, 25, 26, 27, 28, 29, 30, 31,
		32, 33, 34, 35
	},  //d0-d31 dm0 dm1 dm2 dm3
	.cfg_board_common_setting.ddr_vddee_setting = {0},
	.cfg_board_SI_setting_ps.DRAMFreq = 1176,
	.cfg_board_SI_setting_ps.PllBypassEn = 0,
	.cfg_board_SI_setting_ps.training_SequenceCtrl = 0,
	.cfg_board_SI_setting_ps.ddr_odt_config = DDR_DRAM_ODT_W_CS0_ODT0,
	.cfg_board_SI_setting_ps.clk_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.cs_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.ac_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_drv_ohm_p = DDR_SOC_DATA_DRV_ODT_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_drv_ohm_n = DDR_SOC_DATA_DRV_ODT_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_odt_ohm_p = DDR_SOC_DATA_DRV_ODT_60_OHM,
	.cfg_board_SI_setting_ps.soc_data_odt_ohm_n = DDR_SOC_DATA_DRV_ODT_0_OHM,
	.cfg_board_SI_setting_ps.dram_data_drv_ohm = DDR_DRAM_DDR4_DRV_34_OHM,
	.cfg_board_SI_setting_ps.dram_data_odt_ohm = DDR_DRAM_DDR4_ODT_60_OHM,
	.cfg_board_SI_setting_ps.dram_data_wr_odt_ohm = DDR_DRAM_DDR_WR_ODT_0_OHM,
	.cfg_board_SI_setting_ps.dram_ac_odt_ohm = DDR_DRAM_DDR_AC_ODT_0_OHM,
	.cfg_board_SI_setting_ps.dram_data_drv_pull_up_calibration_ohm =
			DDR_DRAM_LPDDR4_ODT_40_OHM,
	.cfg_board_SI_setting_ps.lpddr4_dram_vout_voltage_range_setting =
			DDR_DRAM_LPDDR4_OUTPUT_1_3_VDDQ,
	.cfg_board_SI_setting_ps.dfe_offset = 0,
	.cfg_board_SI_setting_ps.vref_ac_permil = 0,
	.cfg_board_SI_setting_ps.vref_soc_data_permil = 0,
	.cfg_board_SI_setting_ps.vref_dram_data_permil = 0,
	.cfg_board_SI_setting_ps.max_core_timmming_frequency = 0,
	.cfg_board_SI_setting_ps.training_phase_parameter = {0},
	.cfg_board_SI_setting_ps.ac_trace_delay_org = {
		128, 128, 128 + 40, 128, 128, 128, 128, 128,
		384, 384, 384,      384, 384, 384, 384, 384,
		384, 384, 384,      384, 384, 384, 384, 384,
		384, 384, 384,      384, 384, 384, 384, 384,
		384, 384, 384,      384,
	},
	//total 36
	.cfg_ddr_training_delay_ps.ac_trace_delay = {
		128, 128, 128 + 40, 128, 128, 128, 128, 384,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384,
		},

	.cfg_ddr_training_delay_ps.write_dqs_delay[0]  = 341,
	.cfg_ddr_training_delay_ps.write_dqs_delay[1]  = 341,
	.cfg_ddr_training_delay_ps.write_dqs_delay[2]  = 346,
	.cfg_ddr_training_delay_ps.write_dqs_delay[3]  = 346,
	.cfg_ddr_training_delay_ps.write_dqs_delay[4]  = 341,
	.cfg_ddr_training_delay_ps.write_dqs_delay[5]  = 341,
	.cfg_ddr_training_delay_ps.write_dqs_delay[6]  = 341,
	.cfg_ddr_training_delay_ps.write_dqs_delay[7]  = 341,

	.cfg_ddr_training_delay_ps.write_dq_bit_delay[0]  = 415,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[1]  = 410,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[2]  = 417,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[3]  = 401,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[4]  = 423,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[5]  = 402,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[6]  = 405,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[7]  = 407,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[8]  = 410,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[9]  = 417,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[10]  = 383,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[11]  = 419,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[12]  = 386,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[13]  = 418,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[14]  = 400,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[15]  = 412,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[16]  = 401,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[17]  = 404,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[18]  = 409,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[19]  = 380,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[20]  = 422,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[21]  = 379,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[22]  = 423,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[23]  = 393,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[24]  = 400,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[25]  = 376,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[26]  = 397,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[27]  = 416,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[28]  = 397,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[29]  = 419,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[30]  = 397,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[31]  = 397,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[32]  = 378,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[33]  = 395,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[34]  = 375,
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[35]  = 396,

	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[0]  = 281,
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[1]  = 279,
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[2]  = 279,
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[3]  = 283,

	//20220806,when aw419 enable DFE,read_dqs_delay[2]must set 170,138 cause low max frequency
	.cfg_ddr_training_delay_ps.read_dqs_delay[0]  = 170,//123,
	.cfg_ddr_training_delay_ps.read_dqs_delay[1]  = 170,//127,
	.cfg_ddr_training_delay_ps.read_dqs_delay[2]  = 170,//138,
	.cfg_ddr_training_delay_ps.read_dqs_delay[3]  = 170,//129,

	.cfg_ddr_training_delay_ps.read_dq_bit_delay[0]	= 69,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[1]	= 53,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[2]	= 68,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[3]	= 53,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[4]	= 85,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[5]	= 57,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[6]	= 65,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[7]	= 55,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[8]	= 63,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[9]	= 80,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[10]  = 50,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[11]  = 84,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[12]  = 50,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[13]  = 83,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[14]  = 57,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[15]  = 83,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[16]  = 56,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[17]  = 67,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[18]  = 83,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[19]  = 55,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[20]  = 97,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[21]  = 52,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[22]  = 102,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[23]  = 67,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[24]  = 91,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[25]  = 55,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[26]  = 75,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[27]  = 87,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[28]  = 63,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[29]  = 98,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[30]  = 61,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[31]  = 74,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[32]  = 49,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[33]  = 72,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[34]  = 45,
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[35]  = 68,

		//total 72
	.cfg_ddr_training_delay_ps.soc_bit_vref = {
		0,  40, 40, 40, 40, 40, 40, 40,
		40, 40, 40, 40, 40, 40, 40, 40,
		40, 40, 40, 40, 40, 40, 40, 40,
		40, 40, 40, 40, 40, 40, 40, 40,
		40, 40, 40, 40, 40, 48, 40, 48,
		40, 48, 40, 48
	},
		//total 44
	.cfg_ddr_training_delay_ps.dram_bit_vref = {
		0,  32, 32, 32, 32, 32, 32, 32,
		32, 32, 32, 32, 32, 32, 32, 32,
		32, 32, 32, 32, 32, 32, 32, 32,
		32, 32, 32, 32, 32, 32, 32, 32,
		32, 32, 32, 32
	}, //total 36
	.cfg_ddr_training_delay_ps.reserve_training_parameter = {
		//cs0 write dqs,lane0-lane3
		(0 << 7) | 5, (0 << 7) | 0, (0 << 7) | 5, (0 << 7) | 0,
		//(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 5, (0 << 7) | 5,
		//cs1 write dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
		//cs0 read dqs,lane0-lane3
		(1 << 7) | 15, (1 << 7) | 15, (1 << 7) | 20, (1 << 7) | 20,
		//(0 << 7) | 11, (0 << 7) | 15, (0 << 7) | 20, (0 << 7) | 18,
		//cs1 read dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
	},
},
#endif

#ifdef C3_DDR3_1RANK_16bit_T413
	{
	//timing_config,4layer 1pcs ddr3 16bit rank0, T413.
	.cfg_board_common_setting.timming_magic = 0,
	.cfg_board_common_setting.timming_max_valid_configs =
	 sizeof(__ddr_setting[0]) / sizeof(ddr_set_ps0_only_t),
	.cfg_board_common_setting.timming_struct_version = 0,
	.cfg_board_common_setting.timming_struct_org_size = sizeof(ddr_set_ps0_only_t),
	.cfg_board_common_setting.timming_struct_real_size = 0,
	.cfg_board_common_setting.fast_boot = { 0, 0, 0, 0},//{ 0, 0, (1 << 3) | (4)},
	.cfg_board_common_setting.ddr_func = DDR_FUNC | DDR_FUNC_ENABLE_DDR_ID,
	//.cfg_board_common_setting.ddr_func = DDR_FUNC |
	//	DDR_FUNC_CONFIG_DFE_FUNCTION,
	.cfg_board_common_setting.board_id = CONFIG_BOARD_ID_MASK,
	.cfg_board_common_setting.DramType = CONFIG_DDR_TYPE_DDR3,
	.cfg_board_common_setting.dram_rank_config = CONFIG_DDR0_16BIT_CH0,
	.cfg_board_common_setting.DisabledDbyte = CONFIG_DISABLE_D16_D31,//CONFIG_DISABLE_D32_D63
	.cfg_board_common_setting.dram_cs0_base_add = 0,
	.cfg_board_common_setting.dram_cs1_base_add = 0,
	.cfg_board_common_setting.dram_cs0_size_MB = CONFIG_DDR0_SIZE_512MB,
	.cfg_board_common_setting.dram_cs1_size_MB = CONFIG_DDR1_SIZE_0MB,
	.cfg_board_common_setting.dram_x4x8x16_mode = CONFIG_DRAM_MODE_X16,
	.cfg_board_common_setting.Is2Ttiming = CONFIG_USE_DDR_2T_MODE,
	.cfg_board_common_setting.log_level = LOG_LEVEL_BASIC,
	.cfg_board_common_setting.ddr_rdbi_wr_enable =
		DDR_WRITE_READ_DBI_DISABLE,      // DDR_WRITE_READ_DBI_ENABLE,
	.cfg_board_common_setting.pll_ssc_mode = DDR_PLL_SSC_DISABLE,
	.cfg_board_common_setting.org_tdqs2dq = 0,
	.cfg_board_common_setting.reserve1_test_function = { 0 },
	.cfg_board_common_setting.ddr_dmc_remap = DDR_DMC_REMAP_DDR3_16BIT,
	//s4 ddr3 ac pinmux
	.cfg_board_common_setting.ac_pinmux = {
		0, 0, 0, 1, 2, 3,
		11, 14, 13, 5, 25, 6, 27,  0,
		15, 7, 26, 9, 4, 20, 8, 21,
		0, 0, 0, 0, 10, 2, 3, 0,
		0, 1, 12, 22, 0
	},

	.cfg_board_common_setting.ddr_dqs_swap = 0,

	.cfg_board_common_setting.ddr_dq_remap = {
		0, 1, 2, 3, 4,  5, 6, 7,
		16, 17, 18, 19, 20, 21, 22, 23,
		8,  9, 10, 11, 12, 13, 14, 15,
		24, 25, 26, 27, 28, 29, 30, 31,
		32, 34, 33, 35
	},  //d0-d31 dm0 dm1 dm2 dm3
	.cfg_board_common_setting.ddr_vddee_setting = { 0 },
	.cfg_board_SI_setting_ps.DRAMFreq = 912,
	.cfg_board_SI_setting_ps.PllBypassEn = 0,
	.cfg_board_SI_setting_ps.training_SequenceCtrl = 0,
	.cfg_board_SI_setting_ps.ddr_odt_config = DDR_DRAM_ODT_W_CS0_ODT0,
	//DDR_DRAM_ODT_W_CS0_ODT0_CS1_ODT1,
	// DDR_DRAM_ODT_W_CS0_ODT0,
	.cfg_board_SI_setting_ps.clk_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.cs_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.ac_drv_ohm = DDR_SOC_AC_DRV_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_drv_ohm_p = DDR_SOC_DATA_DRV_ODT_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_drv_ohm_n = DDR_SOC_DATA_DRV_ODT_40_OHM,
	.cfg_board_SI_setting_ps.soc_data_odt_ohm_p = DDR_SOC_DATA_DRV_ODT_120_OHM,
	.cfg_board_SI_setting_ps.soc_data_odt_ohm_n = DDR_SOC_DATA_DRV_ODT_120_OHM,
	.cfg_board_SI_setting_ps.dram_data_drv_ohm = DDR_DRAM_DDR3_DRV_40_OHM,
	.cfg_board_SI_setting_ps.dram_data_odt_ohm = DDR_DRAM_DDR3_ODT_120_OHM,
	.cfg_board_SI_setting_ps.dram_data_wr_odt_ohm = DDR_DRAM_DDR_WR_ODT_0_OHM,
	.cfg_board_SI_setting_ps.dram_ac_odt_ohm = DDR_DRAM_DDR_AC_ODT_0_OHM,
	.cfg_board_SI_setting_ps.dram_data_drv_pull_up_calibration_ohm =
		DDR_DRAM_LPDDR4_ODT_40_OHM,
	.cfg_board_SI_setting_ps.lpddr4_dram_vout_voltage_range_setting =
		DDR_DRAM_LPDDR4_OUTPUT_1_3_VDDQ,
	.cfg_board_SI_setting_ps.dfe_offset = 0,
		.cfg_board_SI_setting_ps.vref_ac_permil = 300,
	.cfg_board_SI_setting_ps.vref_soc_data_permil = 0,
		.cfg_board_SI_setting_ps.vref_dram_data_permil = 330,  //330
	.cfg_board_SI_setting_ps.max_core_timmming_frequency = 0,  // 0,
	.cfg_board_SI_setting_ps.training_phase_parameter = { 0 },
	.cfg_board_SI_setting_ps.ac_trace_delay_org = {
		128, 128, 128, 128, 128, 128, 128, 128,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384, 384, 384, 384, 384,
		384, 384, 384, 384
	},              // total 36
	.cfg_ddr_training_delay_ps.ac_trace_delay = {
		128, 128, 128, 128, 128, 128, 128, 128,
		256, 256, 256, 256, 256, 256, 256, 256,
		256, 256, 256, 256, 256, 256, 256, 256,
		256, 256, 256, 256, 256, 256, 256, 256,
		256, 256, 256, 256
	},      // total 36

	.cfg_ddr_training_delay_ps.write_dqs_delay[0] = 0x00000078,// 120
	.cfg_ddr_training_delay_ps.write_dqs_delay[1] = 0x0000007d,// 125
	.cfg_ddr_training_delay_ps.write_dqs_delay[2] = 0x0000009b,// 155
	.cfg_ddr_training_delay_ps.write_dqs_delay[3] = 0x0000008c,// 140
	.cfg_ddr_training_delay_ps.write_dqs_delay[4] = 0x000000cb,// 203
	.cfg_ddr_training_delay_ps.write_dqs_delay[5] = 0x000000cb,// 203
	.cfg_ddr_training_delay_ps.write_dqs_delay[6] = 0x000000cb,// 203
	.cfg_ddr_training_delay_ps.write_dqs_delay[7] = 0x000000c1,// 193
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[0] = 0x000000d6,// 214
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[1] = 0x000000cc,// 204
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[2] = 0x000000c3,// 195
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[3] = 0x000000bc,// 188
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[4] = 0x000000d5,// 213
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[5] = 0x000000ba,// 186
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[6] = 0x000000be,// 190
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[7] = 0x000000c7,// 199
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[8] = 0x000000c6,// 198
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[9] = 0x000000cc,// 204
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[10] = 0x000000b3,// 179
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[11] = 0x000000ca,// 202
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[12] = 0x000000b0,// 176
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[13] = 0x000000cd,// 205
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[14] = 0x000000c0,// 192
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[15] = 0x000000b5,// 181
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[16] = 0x000000ac,// 172
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[17] = 0x000000bc,// 188
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[18] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[19] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[20] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[21] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[22] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[23] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[24] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[25] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[26] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[27] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[28] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[29] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[30] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[31] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[32] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[33] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[34] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[35] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[36] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[37] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[38] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[39] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[40] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[41] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[42] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[43] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[44] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[45] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[46] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[47] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[48] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[49] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[50] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[51] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[52] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[53] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[54] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[55] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[56] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[57] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[58] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[59] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[60] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[61] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[62] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[63] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[64] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[65] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[66] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[67] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[68] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[69] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[70] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.write_dq_bit_delay[71] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[0] = 0x00000277,// 631
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[1] = 0x0000024e,// 590
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[2] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[3] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[4] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[5] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[6] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_gate_delay[7] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_delay[0] = 0x00000076,// 118
	.cfg_ddr_training_delay_ps.read_dqs_delay[1] = 0x00000080,// 128
	.cfg_ddr_training_delay_ps.read_dqs_delay[2] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_delay[3] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dqs_delay[4] = 0x000000f0,// 240
	.cfg_ddr_training_delay_ps.read_dqs_delay[5] = 0x000000f0,// 240
	.cfg_ddr_training_delay_ps.read_dqs_delay[6] = 0x000000f0,// 240
	.cfg_ddr_training_delay_ps.read_dqs_delay[7] = 0x000000f0,// 240
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[0] = 0x0000004e,// 78
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[1] = 0x00000042,// 66
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[2] = 0x00000045,// 69
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[3] = 0x00000039,// 57
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[4] = 0x00000052,// 82
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[5] = 0x00000036,// 54
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[6] = 0x00000040,// 64
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[7] = 0x0000003b,// 59
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[8] = 0x00000042,// 66
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[9] = 0x00000059,// 89
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[10] = 0x00000039,// 57
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[11] = 0x00000055,// 85
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[12] = 0x0000003c,// 60
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[13] = 0x00000057,// 87
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[14] = 0x00000047,// 71
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[15] = 0x00000041,// 65
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[16] = 0x00000039,// 57
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[17] = 0x00000047,// 71
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[18] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[19] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[20] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[21] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[22] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[23] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[24] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[25] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[26] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[27] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[28] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[29] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[30] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[31] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[32] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[33] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[34] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[35] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[36] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[37] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[38] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[39] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[40] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[41] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[42] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[43] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[44] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[45] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[46] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[47] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[48] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[49] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[50] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[51] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[52] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[53] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[54] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[55] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[56] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[57] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[58] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[59] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[60] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[61] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[62] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[63] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[64] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[65] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[66] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[67] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[68] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[69] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[70] = 0x00000000,// 0
	.cfg_ddr_training_delay_ps.read_dq_bit_delay[71] = 0x00000000,// 0

	.cfg_ddr_training_delay_ps.soc_bit_vref[0] = 0,              // 32
	.cfg_ddr_training_delay_ps.soc_bit_vref[1] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[2] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[3] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[4] = 0x20,           // 25
	.cfg_ddr_training_delay_ps.soc_bit_vref[5] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[6] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[7] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[8] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[9] = 0x20,           // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[10] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[11] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[12] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[13] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[14] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[15] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[16] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[17] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[18] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[19] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[20] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[21] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[22] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[23] = 0x20,          // 25
	.cfg_ddr_training_delay_ps.soc_bit_vref[24] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[25] = 0x20,          // 25
	.cfg_ddr_training_delay_ps.soc_bit_vref[26] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[27] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[28] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[29] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[30] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[31] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[32] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[33] = 0x24,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[34] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[35] = 0x24,          // 24

	.cfg_ddr_training_delay_ps.soc_bit_vref[36] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[37] = 0x24,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[38] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[39] = 0x24,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[40] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[41] = 0x24,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[42] = 0x20,          // 24
	.cfg_ddr_training_delay_ps.soc_bit_vref[43] = 0x24,          // 24

	.cfg_ddr_training_delay_ps.dram_bit_vref[0] = 0x00000000,    // 0X5b,// 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[1] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[2] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[3] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[4] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[5] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[6] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[7] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[8] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[9] = 0x00000000,    // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[10] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[11] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[12] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[13] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[14] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[15] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[16] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[17] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[18] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[19] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[20] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[21] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[22] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[23] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[24] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[25] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[26] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[27] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[28] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[29] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[30] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[31] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[32] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[33] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[34] = 0x00000000,   // 0
	.cfg_ddr_training_delay_ps.dram_bit_vref[35] = 0x00000000,   // 0

	.cfg_ddr_training_delay_ps.reserve_training_parameter = {
		//cs0 write dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
		//cs1 write dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
		//cs0 read dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
		//cs1 read dqs,lane0-lane3
		(0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0, (0 << 7) | 0,
	},
},
#endif

};
