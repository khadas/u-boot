/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>
#include <FreeRTOS.h>
#include <task.h>
#include <common.h>
#include <n200_func.h>
#include <timer_source.h>
#include <interrupt.h>
#include <irq.h>
#include <semphr.h>
#include <eth-data.h>
#include "mac.h"
#include <hwcrypto.h>
#include "mac_eqos.h"
#include "phy.h"

#define DRV_NAME_PREFIX			"EMAC: "

#define MAC_EQOS_REG_BASE		ETH_REG_BASE

#ifdef IRQ_ETH_MAC
#define IRQ_ETH_MAC_NUM			IRQ_ETH_MAC
#endif /* IRQ_ETH_MAC */

#define MAC_DMA_BUFFER_SRAM(NAME, SIZE) uint8_t NAME[SIZE] __section(".dma_buffer") __aligned(64)
#define MAC_DESC_SRAM(NAME) struct eqos_desc NAME __section(".dma_buffer") __aligned(16)

static volatile struct eqos_mac_regs *
mac_regs = (struct eqos_mac_regs *)(MAC_EQOS_REG_BASE);
static volatile struct eqos_mtl_regs *
mtl_regs = (struct eqos_mtl_regs *)(MAC_EQOS_REG_BASE + EQOS_MTL_REGS_BASE);
static volatile struct eqos_dma_regs *
dma_regs = (struct eqos_dma_regs *)(MAC_EQOS_REG_BASE + EQOS_DMA_REGS_BASE);

static volatile MAC_DMA_BUFFER_SRAM(tx_dma_buf_sram, EQOS_MAX_PACKET_SIZE);
static volatile MAC_DMA_BUFFER_SRAM(rx_dma_buf_sram, EQOS_MAX_PACKET_SIZE);
static volatile MAC_DESC_SRAM(tx_desc_sram);
static volatile MAC_DESC_SRAM(rx_desc_sram);

static volatile uint8_t *tx_dma_buf_op_cpu = tx_dma_buf_sram;		/* cpu-accessible */
static volatile uint8_t *rx_dma_buf_op_cpu = rx_dma_buf_sram;		/* cpu-accessible */
static volatile struct eqos_desc *tx_desc_op_cpu = &tx_desc_sram;	/* cpu-accessible */
static volatile struct eqos_desc *rx_desc_op_cpu = &rx_desc_sram;	/* cpu-accessible */

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
static volatile uint8_t *tx_dma_buf_op_mac;				/* mac-accessible */
static volatile uint8_t *rx_dma_buf_op_mac;				/* mac-accessible */
static volatile struct eqos_desc *tx_desc_op_mac;			/* mac-accessible */
static volatile struct eqos_desc *rx_desc_op_mac;			/* mac-accessible */
#else
#define tx_dma_buf_op_mac tx_dma_buf_op_cpu
#define rx_dma_buf_op_mac rx_dma_buf_op_cpu
#define tx_desc_op_mac tx_desc_op_cpu
#define rx_desc_op_mac rx_desc_op_cpu
#endif /* CONFIG_HWCRYPTO */

/* Count Tx/Rx */
#if defined(DEBUG)
static uint32_t debug_tx_count;
static uint32_t debug_rx_count;
static uint32_t debug_tx_count_last;
static uint32_t debug_rx_count_last;
static TaskHandle_t debugTask;
#endif /* DEBUG */

/* Only enabled if interrupt number is defined */
#if defined(IRQ_ETH_MAC_NUM)
static SemaphoreHandle_t rxSemaphore;
static SemaphoreHandle_t txSemaphore;

static void prvMacIrqHandler(void)
{
	BaseType_t txReschedule = pdFALSE;
	BaseType_t rxReschedule = pdFALSE;

	if (dma_regs->ch0_status & EQOS_DMA_CH0_INTERRUPT_TI)
		xSemaphoreGiveFromISR(txSemaphore, &txReschedule);

	if (dma_regs->ch0_status & EQOS_DMA_CH0_INTERRUPT_RI)
		xSemaphoreGiveFromISR(rxSemaphore, &rxReschedule);

	/* Clear TI/RI */
	dma_regs->ch0_status |= EQOS_DMA_CH0_INTERRUPT_NI;

	portYIELD_FROM_ISR(txReschedule || rxReschedule);
}
#endif

#if defined(DEBUG)
static void prvMacDebugTask(void *pvParameters)
{
	(void)pvParameters;

	while (1) {
		vTaskDelay(pdMS_TO_TICKS(1000));
		printf("Tx:%u Rx:%u [Tx %uf/S Rx %uf/S]\n", debug_tx_count, debug_rx_count,
		       debug_tx_count - debug_tx_count_last, debug_rx_count - debug_rx_count_last);
		debug_tx_count_last = debug_tx_count;
		debug_rx_count_last = debug_rx_count;
	}

	vTaskDelete(NULL);
}
#endif /* DEBUG */

void vMacGetHwAddr(uint8_t *hwaddr)
{
	uint32_t mac_addr_hi = mac_regs->address0_high;
	uint32_t mac_addr_lo = mac_regs->address0_low;

	memcpy(hwaddr, &mac_addr_lo, 4);
	memcpy(hwaddr + 4, &mac_addr_hi, 2);
}

void vMacSpeedSelect(enum MacSpeed speed)
{
	switch (speed) {
	case MAC_SPEED_100M:
		mac_regs->configuration |=
			EQOS_MAC_CONFIGURATION_PS | EQOS_MAC_CONFIGURATION_FES;
		printf(DRV_NAME_PREFIX "SPEED 100M\n");
		break;
	case MAC_SPEED_1000M:
		mac_regs->configuration &=
			~(EQOS_MAC_CONFIGURATION_PS | EQOS_MAC_CONFIGURATION_FES);
		printf(DRV_NAME_PREFIX "SPEED 1000M\n");
		break;
	case MAC_SPEED_2500M:
		mac_regs->configuration &= ~EQOS_MAC_CONFIGURATION_PS;
		mac_regs->configuration |= EQOS_MAC_CONFIGURATION_FES;
		printf(DRV_NAME_PREFIX "SPEED 2500M\n");
		break;
	default:
		printf(DRV_NAME_PREFIX "SPEED UNSUPPORTED\n");
	}
}

bool xMacInit(void)
{
	uint16_t i;
	uint32_t mac_addr_hi;
	uint32_t mac_addr_lo;
	enum MacSpeed mac_speed = MAC_SPEED_UNUSED;
	char exist_irq = 'N';
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	struct vdma_info info;
	uint8_t *ptr;
#endif /* CONFIG_HWCRYPTO */

	(void)mtl_regs;

	/* Backup MAC address */
	mac_addr_hi = mac_regs->address0_high;
	mac_addr_lo = mac_regs->address0_low;

	/* Backup MAC speed */
	if ((mac_regs->configuration & EQOS_MAC_CONFIGURATION_PS) &&
	    (mac_regs->configuration & EQOS_MAC_CONFIGURATION_FES)) {
		mac_speed = MAC_SPEED_100M;
	} else if (!((mac_regs->configuration & EQOS_MAC_CONFIGURATION_PS) ||
		     (mac_regs->configuration & EQOS_MAC_CONFIGURATION_FES))) {
		mac_speed = MAC_SPEED_1000M;
	} else if (!(mac_regs->configuration & EQOS_MAC_CONFIGURATION_PS) &&
		    (mac_regs->configuration & EQOS_MAC_CONFIGURATION_FES)) {
		mac_speed = MAC_SPEED_2500M;
	}

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	ptr = (uint8_t *)ETH_DRAM_ADDR;
	tx_dma_buf_op_mac = ptr;
	ptr += sizeof(tx_dma_buf_sram);
	rx_dma_buf_op_mac = ptr;
	ptr += sizeof(rx_dma_buf_sram);
	tx_desc_op_mac = (struct eqos_desc *)ptr;
	ptr += sizeof(tx_desc_sram);
	rx_desc_op_mac = (struct eqos_desc *)ptr;
#if defined(DEBUG)
	printf(DRV_NAME_PREFIX "TX BUF: %p\n", tx_dma_buf_op_mac);
	printf(DRV_NAME_PREFIX "RX BUF: %p\n", rx_dma_buf_op_mac);
	printf(DRV_NAME_PREFIX "TX DES: %p\n", tx_desc_op_mac);
	printf(DRV_NAME_PREFIX "RX DES: %p\n", rx_desc_op_mac);
#endif /* DEBUG */
#endif /* CONFIG_HWCRYPTO */

	/*
	 * Software Reset:
	 * When this bit is set, the MAC and the DMA controller reset the
	 * logic and all internal registers of the DMA, MTL, and MAC
	 */
	dma_regs->mode |= EQOS_DMA_MODE_SWR;
	for (i = 1000; i && (dma_regs->mode & EQOS_DMA_MODE_SWR); i--)
		udelay(1);
	if (i == 0) {
		printf(DRV_NAME_PREFIX "RST TO\n");
		return false;
	}

	/* Transmit Threshold Control: 512BYTES */
	mtl_regs->txq0_operation_mode = 0x000f0078;

	mac_regs->configuration = EQOS_MAC_CONFIGURATION_CST |
				  EQOS_MAC_CONFIGURATION_ACS |
				  EQOS_MAC_CONFIGURATION_DM;

	vMacSpeedSelect(mac_speed);

	if (mac_regs->hw_feature0 & EQOS_MAC_HW_FEATURE0_PCSSEL) {
		/* Disable auto-negotiation */
		mac_regs->an_control &= ~EQOS_MAC_AN_CONTROL_AN_ENABLE;
		/* Enable SGMII RAL */
		mac_regs->an_control |= EQOS_MAC_AN_CONTROL_SGMRAL;
	}

	/* Restore MAC address */
	mac_regs->address0_high = mac_addr_hi;
	mac_regs->address0_low = mac_addr_lo;

	/* DMA performance configuration */
	dma_regs->sysbus_mode = (2 << EQOS_DMA_SYSBUS_MODE_RD_OSR_LMT_SHIFT) |
				EQOS_DMA_SYSBUS_MODE_EAME | EQOS_DMA_SYSBUS_MODE_BLEN16 |
				EQOS_DMA_SYSBUS_MODE_BLEN8 | EQOS_DMA_SYSBUS_MODE_BLEN4;

	/* Set up descriptors */
	rx_desc_op_cpu->des0 = (uint32_t)rx_dma_buf_op_mac;
	rx_desc_op_cpu->des3 = EQOS_RDES3_OWN | EQOS_RDES3_BUF1V;

#if defined(IRQ_ETH_MAC_NUM)
	rx_desc_op_cpu->des3 |= EQOS_RDES3_IOC;

	rxSemaphore = xSemaphoreCreateBinary();
	configASSERT(rxSemaphore != NULL);
	txSemaphore = xSemaphoreCreateBinary();
	configASSERT(txSemaphore != NULL);
	xSemaphoreGive(txSemaphore);

	/* Mask all MMC interrupts */
	mac_regs->mmc_rx_interrupt_mask = 0xffffffff;
	mac_regs->mmc_tx_interrupt_mask = 0xffffffff;
	mac_regs->mmc_ipc_rx_interrupt_mask = 0xffffffff;

	/* Enable MAC IRQ */
	RegisterIrq(IRQ_ETH_MAC_NUM, 2, prvMacIrqHandler);
	EnableIrq(IRQ_ETH_MAC_NUM);
	/* Change to level trigger to ensure interrupts can be handled correctly */
	eclic_set_level_trig(GetIrqInner(IRQ_ETH_MAC_NUM));
	/* Enable DMA CH0 interrupt */
	dma_regs->ch0_interrupt_enable |= EQOS_DMA_CH0_INTERRUPT_NI |
					  EQOS_DMA_CH0_INTERRUPT_TI |
					  EQOS_DMA_CH0_INTERRUPT_RI;
	exist_irq = 'Y';
#endif /* IRQ_ETH_MAC_NUM */

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = sizeof(struct eqos_desc);
	info.src = (void *)rx_desc_op_cpu;
	info.dest = (void *)rx_desc_op_mac;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */

	/* Configure channel 0 */
	dma_regs->ch0_txdesc_list_haddress = 0;
	dma_regs->ch0_txdesc_list_address = (uint32_t)tx_desc_op_mac;
	dma_regs->ch0_txdesc_ring_length = 0; /* One desc */
	dma_regs->ch0_rxdesc_list_haddress = 0;
	dma_regs->ch0_rxdesc_list_address = (uint32_t)rx_desc_op_mac;
	dma_regs->ch0_rxdesc_ring_length = 0; /* One desc */

	/* Transmitter/Receiver Start (Align: 4 * 16 = 64bytes) */
	dma_regs->ch0_tx_control = (16 << EQOS_DMA_CH0_TX_CONTROL_TXPBL_SHIFT) |
				   EQOS_DMA_CH0_TX_CONTROL_OSF |
				   EQOS_DMA_CH0_TX_CONTROL_ST;
	dma_regs->ch0_rx_control = (16 << EQOS_DMA_CH0_RX_CONTROL_RXPBL_SHIFT) |
				   (EQOS_MAX_PACKET_SIZE << EQOS_DMA_CH0_RX_CONTROL_RBSZ_SHIFT) |
				   EQOS_DMA_CH0_RX_CONTROL_SR;

	dma_regs->ch0_rxdesc_tail_pointer = (uint32_t)rx_desc_op_mac;

	/* Transmitter/Receiver Enable */
	mac_regs->configuration |= EQOS_MAC_CONFIGURATION_TE |
				   EQOS_MAC_CONFIGURATION_RE;

#if defined(DEBUG)
	debug_tx_count = 0;
	debug_rx_count = 0;
	debug_tx_count_last = 0;
	debug_rx_count_last = 0;
	xTaskCreate(prvMacDebugTask, "MacDebugTask", configMINIMAL_STACK_SIZE,
		    NULL, tskIDLE_PRIORITY + 3, &debugTask);
#endif /* DEBUG */

	printf(DRV_NAME_PREFIX "UP (IRQ:%c)\n", exist_irq);

	/* DMA CH0 bus check */
	if (dma_regs->ch0_status & (BIT(21) | BIT(20) | BIT(19) | BIT(18) | BIT(17) | BIT(16)))
		printf(DRV_NAME_PREFIX "DMA BUS ERROR (0x%08x)\n", dma_regs->ch0_status);

	return true;
}

int xMacFreePkt(uint8_t *packet)
{
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	struct vdma_info info;
#endif /* CONFIG_HWCRYPTO */

	if (packet != (uint8_t *)rx_dma_buf_op_cpu) {
		printf(DRV_NAME_PREFIX "PKT FAIL\n");
		return -pdFREERTOS_ERRNO_EINVAL;
	}

	rx_desc_op_cpu->des0 = (uint32_t)rx_dma_buf_op_mac;
	rx_desc_op_cpu->des1 = 0;
	rx_desc_op_cpu->des2 = 0;
	rx_desc_op_cpu->des3 = EQOS_RDES3_OWN | EQOS_RDES3_BUF1V;
#if defined(IRQ_ETH_MAC_NUM)
	rx_desc_op_cpu->des3 |= EQOS_RDES3_IOC;
#endif /* IRQ_ETH_MAC_NUM */

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = sizeof(struct eqos_desc);
	info.src = (void *)rx_desc_op_cpu;
	info.dest = (void *)rx_desc_op_mac;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */

	dma_regs->ch0_rxdesc_tail_pointer = (uint32_t)rx_desc_op_mac;

	return 0;
}

int xMacRecv(uint8_t **packetp)
{
	int length;
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	struct vdma_info info;
#endif /* CONFIG_HWCRYPTO */

#if defined(IRQ_ETH_MAC_NUM)
	if (xSemaphoreTake(rxSemaphore, pdMS_TO_TICKS(40)) != pdTRUE) {
		if (dma_regs->ch0_status & EQOS_DMA_CH0_INTERRUPT_RI) {
			printf(DRV_NAME_PREFIX "R-IRQ MIS\n");
			dma_regs->ch0_status |= EQOS_DMA_CH0_INTERRUPT_RI;
		} else {
			return -pdFREERTOS_ERRNO_EAGAIN;
		}
	}
#else
	uint16_t i;

	for (i = 40000; i; i--) {
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
		info.size = sizeof(struct eqos_desc);
		info.src = (void *)rx_desc_op_mac;
		info.dest = (void *)rx_desc_op_cpu;
		xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */
		if (!(rx_desc_op_cpu->des3 & EQOS_RDES3_OWN))
			break;
		udelay(1);
	}
	if (i == 0)
		return -pdFREERTOS_ERRNO_EAGAIN;
#endif /* IRQ_ETH_MAC_NUM */

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = sizeof(struct eqos_desc);
	info.src = (void *)rx_desc_op_mac;
	info.dest = (void *)rx_desc_op_cpu;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */

	length = rx_desc_op_cpu->des3 & 0x7fff;

	/* Invalid frame */
	if (length == 0) {
		xMacFreePkt((uint8_t *)rx_dma_buf_op_cpu);
		return -pdFREERTOS_ERRNO_EAGAIN;
	}

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = (uint32_t)length;
	info.src = (void *)rx_dma_buf_op_mac;
	info.dest = (void *)rx_dma_buf_op_cpu;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */
	*packetp = (uint8_t *)rx_dma_buf_op_cpu;

#if defined(DEBUG)
	debug_rx_count++;
#endif /* DEBUG */

	return length;
}

void vMacSendTo(uint8_t *dst, uint8_t *src, uint16_t type, void *payload, int length)
{
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	struct vdma_info info;
#endif /* CONFIG_HWCRYPTO */

#if defined(IRQ_ETH_MAC_NUM)
	if (xSemaphoreTake(txSemaphore, pdMS_TO_TICKS(40)) != pdTRUE) {
		if (dma_regs->ch0_status & EQOS_DMA_CH0_INTERRUPT_TI) {
			printf(DRV_NAME_PREFIX "T-IRQ MIS\n");
			dma_regs->ch0_status |= EQOS_DMA_CH0_INTERRUPT_TI;
		} else {
			printf(DRV_NAME_PREFIX "SEND TO\n");	// Last time
		}
	}
#else
	uint16_t i;

	/* Waiting for the last data transfer to complete */
	for (i = 40000; i; i--) {
#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
		info.size = sizeof(struct eqos_desc);
		info.src = (void *)tx_desc_op_mac;
		info.dest = (void *)tx_desc_op_cpu;
		xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */
		if (!(tx_desc_op_cpu->des3 & EQOS_TDES3_OWN))
			break;
		udelay(1);
	}
	if (i == 0)
		printf(DRV_NAME_PREFIX "SEND TO\n");
#endif /* IRQ_ETH_MAC_NUM */

	if (length > (EQOS_MAX_PACKET_SIZE - 14) || length < 0) {
		printf(DRV_NAME_PREFIX "INVAL LEN\n");
		return;
	}

	memcpy((void *)(tx_dma_buf_op_cpu + 0), dst, 6);
	memcpy((void *)(tx_dma_buf_op_cpu + 6), src, 6);
	memcpy((void *)(tx_dma_buf_op_cpu + 12), &type, 2);
	memcpy((void *)(tx_dma_buf_op_cpu + 14), payload, length);

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = 14 + (uint32_t)length;
	info.src = (void *)tx_dma_buf_op_cpu;
	info.dest = (void *)tx_dma_buf_op_mac;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */

	tx_desc_op_cpu->des0 = (uint32_t)tx_dma_buf_op_mac;
	tx_desc_op_cpu->des1 = 0;
	tx_desc_op_cpu->des2 = 14 + length;
	tx_desc_op_cpu->des3 = EQOS_TDES3_OWN | EQOS_TDES3_FD | EQOS_TDES3_LD | length;
#if defined(IRQ_ETH_MAC_NUM)
	tx_desc_op_cpu->des2 |= EQOS_TDES2_IOC;
#endif /* IRQ_ETH_MAC_NUM */

#if defined(CONFIG_HWCRYPTO) /* Only S6 uses */
	info.size = sizeof(struct eqos_desc);
	info.src = (void *)tx_desc_op_cpu;
	info.dest = (void *)tx_desc_op_mac;
	xVDMATransfer(&info);
#endif /* CONFIG_HWCRYPTO */

	dma_regs->ch0_txdesc_tail_pointer = (uint32_t)tx_desc_op_mac;

#if defined(DEBUG)
	debug_tx_count++;
#endif /* DEBUG */
}

void vMacSend(void *packet, int length)
{
	uint8_t *p = (uint8_t *)packet;

	vMacSendTo(p, p + 6, *(uint16_t *)(p + 12), p + 14, length - 14);
}

void vMacDeinit(void)
{
	mac_regs->configuration &= ~(EQOS_MAC_CONFIGURATION_TE |
				     EQOS_MAC_CONFIGURATION_RE);

#if defined(IRQ_ETH_MAC_NUM)
	DisableIrq(IRQ_ETH_MAC_NUM);
	UnRegisterIrq(IRQ_ETH_MAC_NUM);
	vSemaphoreDelete(rxSemaphore);
	vSemaphoreDelete(txSemaphore);
#endif /* IRQ_ETH_MAC_NUM */

#if defined(DEBUG)
	vTaskDelete(debugTask);
#endif /* DEBUG */

	printf(DRV_NAME_PREFIX "DOWN\n");
}

#if defined(CONFIG_ETHERNET_PHY)
static int xMdioTransfer(uint8_t phyAddr, uint8_t regAddr, bool is_read)
{
	int16_t timeout = 10000;
	uint32_t io_type = is_read ? EQOS_MAC_MDIO_ADDRESS_GOC_READ :
			   EQOS_MAC_MDIO_ADDRESS_GOC_WRITE;

	/* Set the phy address */
	mac_regs->mdio_address &= ~(0x1f << EQOS_MAC_MDIO_ADDRESS_PA_SHIFT);
	mac_regs->mdio_address |= (phyAddr & 0x1f) << EQOS_MAC_MDIO_ADDRESS_PA_SHIFT;

	/* Set the phy chip register address */
	mac_regs->mdio_address &= ~(0x1f << EQOS_MAC_MDIO_ADDRESS_RDA_SHIFT);
	mac_regs->mdio_address |= (regAddr & 0x1f) << EQOS_MAC_MDIO_ADDRESS_RDA_SHIFT;

	/* Configure the MDC clock frequency of MDIO */
	mac_regs->mdio_address &= ~(0xf << EQOS_MAC_MDIO_ADDRESS_CR_SHIFT);
	mac_regs->mdio_address |= (EQOS_MAC_MDIO_ADDRESS_CR_150_250 <<
				   EQOS_MAC_MDIO_ADDRESS_CR_SHIFT);
	mac_regs->mdio_address &= ~(0x1f << EQOS_MAC_MDIO_ADDRESS_RDA_SHIFT);
	mac_regs->mdio_address |= (regAddr & 0x1f) << EQOS_MAC_MDIO_ADDRESS_RDA_SHIFT;

	mac_regs->mdio_address &= ~(0xf << EQOS_MAC_MDIO_ADDRESS_CR_SHIFT);
	mac_regs->mdio_address |= (EQOS_MAC_MDIO_ADDRESS_CR_150_250 <<
				   EQOS_MAC_MDIO_ADDRESS_CR_SHIFT);

	/* Set [Read/Write] mode */
	mac_regs->mdio_address &= ~(0x3 << EQOS_MAC_MDIO_ADDRESS_GOC_SHIFT);
	mac_regs->mdio_address |= (io_type << EQOS_MAC_MDIO_ADDRESS_GOC_SHIFT);

	/* Start Transfer */
	mac_regs->mdio_address |= EQOS_MAC_MDIO_ADDRESS_GB;

	/* Waiting for completion */
	while ((mac_regs->mdio_address & EQOS_MAC_MDIO_ADDRESS_GB) && timeout--)
		udelay(1);

	return timeout < 0 ? -pdFREERTOS_ERRNO_ETIMEDOUT : 0;
}

int xMdioRead(uint8_t phyAddr, uint8_t regAddr)
{
	int ret;

	ret = xMdioTransfer(phyAddr, regAddr, true);
	if (ret)
		return ret;

	return (int)mac_regs->mdio_data;
}

int xMdioWrite(uint8_t phyAddr, uint8_t regAddr, uint16_t value)
{
	mac_regs->mdio_data = value;

	return xMdioTransfer(phyAddr, regAddr, false);
}
#endif /* CONFIG_ETHERNET_PHY */

#if defined(MAC_EQOS_SELF_TEST)
static volatile uint32_t tx_count;
static volatile uint32_t rx_count;
static volatile bool tx_en;
static volatile bool rx_en;

static void prvMacSelfTestRxTask(void *pvParameters)
{
	TaskHandle_t testTask = (TaskHandle_t)pvParameters;
	uint8_t *rxbuff;

	xTaskNotifyGive(testTask);

	while (rx_en) {
		if (xMacRecv(&rxbuff) < 0)
			continue;
		rx_count++;
		xMacFreePkt(rxbuff);
	}

	xTaskNotifyGive(testTask);

	vTaskDelete(NULL);
}

static void prvMacSelfTestTxTask(void *pvParameters)
{
	TaskHandle_t testTask = (TaskHandle_t)pvParameters;
	uint8_t i = 0;
	uint8_t hwaddr[6];
	uint8_t send_buf[] = {
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// dst
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00,	// src
		0xff, 0xff,				// type
		'A', 'B', 'C', 'D', 'E', '1', '2',	// data
	};

	vMacGetHwAddr(hwaddr);
	printf("MAC Address: ");
	for (i = 0; i < 6; i++)
		printf("%02X%c", hwaddr[i], i < (6-1) ? ':' : '\n');

	memcpy(send_buf, hwaddr, 6);
	memcpy(send_buf + 6, hwaddr, 6);

	xTaskNotifyGive(testTask);

	while (tx_en) {
		vMacSend(send_buf, sizeof(send_buf));
		tx_count++;
	}

	xTaskNotifyGive(testTask);

	vTaskDelete(NULL);
}

static void prvMacSelfTestTask(void *pvParameters)
{
	TaskHandle_t testTask = xTaskGetCurrentTaskHandle();

	(void)pvParameters;

	vTaskDelay(pdMS_TO_TICKS(1000));

	printf("MAC Self-Test\n");

	vMacInit();

	/* Set loopback */
	mac_regs->configuration |= EQOS_MAC_CONFIGURATION_LM;
	vTaskDelay(pdMS_TO_TICKS(40));

	/* Rx task */
	rx_count = 0;
	rx_en = true;
	xTaskCreate(prvMacSelfTestRxTask, "MacSelfTestRxTask", configMINIMAL_STACK_SIZE,
		    (void *)testTask, tskIDLE_PRIORITY + 3, NULL);
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

	/* Tx task */
	tx_count = 0;
	tx_en = true;
	xTaskCreate(prvMacSelfTestTxTask, "MacSelfTestTxTask", configMINIMAL_STACK_SIZE,
		    (void *)testTask, tskIDLE_PRIORITY + 3, NULL);
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

	/* Count 1 second */
	vTaskDelay(pdMS_TO_TICKS(1000));
	tx_en = false;
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
	rx_en = false;
	ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

	/* Clear loopback */
	mac_regs->configuration &= ~EQOS_MAC_CONFIGURATION_LM;

	vMacDeinit();

	printf("Tx: %u, Rx:%u\n", tx_count, rx_count);

	vTaskDelete(NULL);
}

void vMacSelfTest(void)
{
	xTaskCreate(prvMacSelfTestTask, "MacSelfTestTask", configMINIMAL_STACK_SIZE,
		    NULL, tskIDLE_PRIORITY + 3, NULL);
}
#endif /* MAC_EQOS_SELF_TEST */
