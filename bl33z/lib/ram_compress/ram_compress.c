// SPDX-License-Identifier: (GPL-2.0+ OR MIT)
/*
 * Copyright (c) 2019 Amlogic, Inc. All rights reserved.
 */

#include <string.h>
#include <serial.h>
#include <stdint.h>
#include <lz4.h>
#include <ram_compress.h>
#include <arch.h>
#include <stdio.h>
#include <timer.h>
#include <watchdog.h>
#include <string.h>
#include <io.h>
#include <cache_v8.h>
#include <md5.h>

/* a must be order of 2 */
#define __ALIGN(x, mask)		(((x) + (mask)) & ~(mask))
#define ALIGN(x, a)			__ALIGN(x, a - 1)
typedef void (*cb)(unsigned long processed, unsigned long total);

#define MD5_DIGEST_LENGTH 16
static unsigned char md5_hex[MD5_DIGEST_LENGTH + 1] = {0};
static char md5_str[MD5_DIGEST_LENGTH * 2 + 1] = {0};

unsigned int bl3x_secure_start;
unsigned int bl3x_secure_end;
unsigned char debug_enable = 1;
typedef unsigned int  u32;
typedef unsigned long u64;

static void run_callback(cb cbf, unsigned long processed, unsigned long total)
{
	if (cbf)
		cbf(processed, total);
}

static int check_over_flow(struct ram_compress_info    *rci,
			   unsigned int wrap_size)
{
	signed long total_process;
	signed long total_used;

	total_used    = rci->total_zip_size +
			rci->curr_zip_size  +
			wrap_size;
	total_process = rci->total_processed +
			rci->curr_processed;

	if (total_used >= total_process) {
		if (debug_enable) {
			serial_puts("==> Full processed:0x");
			serial_put_hex(rci->total_processed, 64);
			serial_puts(", cur processed:0x");
			serial_put_hex(rci->curr_processed, 64);
			serial_puts("\n");
			serial_puts("==> Full compress:0x");
			serial_put_hex(rci->total_zip_size, 64);
			serial_puts(", cur compress:0x");
			serial_put_hex(rci->curr_zip_size, 64);
			serial_puts(", reserved:0x");
			serial_put_hex(wrap_size, 32);
			serial_puts(",  --- OVER FLOW!!!\n");
		}
		return -1;
	}
	return 0;
}

static unsigned char *get_stride(size_t  *stride,
				 struct ram_compress_info *rci,
				 struct ram_compress_section *rcs,
				 unsigned int *avail)
{
	unsigned int mem_avail = 0;
	unsigned char *out_buf = NULL;
	unsigned int pad_size = 2 * sizeof(unsigned int);

	mem_avail = (rci->total_processed - rci->total_zip_size) +
		    (rci->curr_processed  - rci->curr_zip_size);

	*avail = mem_avail;
	/*
	 * if existing memory gap (space between the end of compressed
	 * content and the beginning address of the ram that is going to
	 * be compressed next) is less than 3MBytes, then use default
	 * compress buffer; otherwise, use this memory gap as much as
	 * possible for compress
	 */
	if (mem_avail <= SELF_COMPRESS_THRESHOLD) {
		/*
		 * leave somespace to keep safe if compressed size
		 * is larger than input size
		 */
		*stride = rci->rcwi->output_buffer_size - 16 * 1024;
		out_buf = rci->rcwi->temp_output_buffer;
	} else {
		*stride = (mem_avail / SZ_1M) * SZ_1M - 256 * 1024;
		out_buf = rci->output_fp + rci->curr_zip_size + pad_size;
	}
	/*
	 * Limit stride to max section size. If some section
	 * of compressed data is polluted by out coming process,
	 * then we can still have other compressed block data to use.
	 * Other wize the whole section may not be used.
	 */
	if (*stride > rci->rcwi->max_zip_section_size)
		*stride = rci->rcwi->max_zip_section_size;

	/* last block to compress */
	if ((*stride + rci->curr_processed) > rcs->section_size)
		*stride = rcs->section_size - rci->curr_processed;

	return out_buf;
}

static int zip_one_section(struct ram_compress_info *rci,
			   struct ram_compress_section *rcs,
			   int wrap_size, unsigned int total_ram)
{
	unsigned char *srcaddr, *dstaddr, *out_buf;
	size_t stride, out_size;
	int ret, slice = 0;
	int pad_size = sizeof(unsigned int);
	unsigned int mem_avail = 0;

	/* start_phyaddr can be 0 */
	if (!rci || !rci->rcwi ||
	    !rci->rcwi->temp_output_buffer ||
	    !rci->rcwi->temp_work_buffer) {
		return EINVALID_ARG;
	}
	serial_puts("####### run zip section start. ########\n");
	rci->curr_processed = 0;
	rci->curr_zip_size  = 0;
	while (rci->curr_processed < rcs->section_size) {
		srcaddr = (unsigned char *)rcs->phy_addr + rci->curr_processed;
		dstaddr = rci->output_fp + rci->curr_zip_size;
		out_buf = get_stride(&stride, rci, rcs, &mem_avail);
		memset(out_buf, 0, stride);
		/* tell system we are alive */
		if (rci->rcwi->hear_beat)
			rci->rcwi->hear_beat();

		if (debug_enable) {
			serial_puts("compressing address:0x");
			serial_put_hex((unsigned long)srcaddr, 48);
			serial_puts(", free space:0x");
			serial_put_hex(mem_avail, 32);
			serial_puts(", out_buf:0x");
			//serial_put_hex((unsigned long)out_buf, 48);
			serial_puts(" ,stride:0x");
			serial_put_hex(stride, 32);
		}
		ret = lz4_compress(srcaddr, stride, out_buf,
				   &out_size, rci->rcwi->temp_work_buffer);
		if (debug_enable) {
			serial_puts(" -> 0x");
			serial_put_hex(out_size, 32);
			serial_puts("\n");
		}
		if (ret < 0) {
			/* compress failed, return immediately */
			if (debug_enable) {
				serial_puts("compress ");
				serial_put_hex((unsigned long)srcaddr, 32);
				serial_puts(" failed:");
				serial_put_hex(ret, 32);
				serial_puts("\n");
			}
			return ECOMPRESS_FAILE;
		}

		rci->curr_processed += stride;
		rci->curr_zip_size  += out_size + 2 * pad_size;
		if (check_over_flow(rci, wrap_size)) {
			if (!slice)
				return NEED_RETRY;
			else
				return ECOMPRESS_OVERFLOW;
		}

		slice++;
		/*
		 * copy compressed length info and stride to destination
		 */
		memcpy(dstaddr, &out_size, pad_size);
		memcpy(dstaddr + pad_size, &(stride), pad_size);
		/*
		 * copy compressed content if not in-place compression
		 */
		if (out_buf == rci->rcwi->temp_output_buffer)
			memcpy(dstaddr + 2 * pad_size, out_buf, out_size);

		/*
		 *update progress bar
		 */
		run_callback(rci->rcwi->progress_update,
			     rci->total_processed + rci->curr_processed,
			     total_ram);
	}

	return slice;
}

unsigned long ram_compress_all(struct ram_compress_full *rcf,
		     struct ram_compress_work_info *rcwi)
{
	unsigned char *ramfile_base = NULL;
	unsigned char *current_fp  = NULL;

	struct ram_compress_info            rci;
	struct ram_compress_section        *rcs;
	struct ram_compress_file_header    *rcfh;
	struct ram_compress_section_header *rcsh;

	unsigned int i = 0, wrap_size = 0;
	int ret, sz_rcsh, sz_rcfh;

	if (!rcf || !rcf->section_count)
		return EINVALID_ARG;

	sz_rcsh = sizeof(struct ram_compress_section_header);
	sz_rcfh = sizeof(struct ram_compress_file_header);

	/* setup ram_compress_info */
	memset(&rci, 0, sizeof(rci));
	rci.rcwi = rcwi;

	/* skip the header */
	ramfile_base = rcf->store_phy_addr;
	current_fp   = ramfile_base + sz_rcfh;

	/* going through all ram segments and compress them one by one */
	for (i = 0; i < rcf->section_count; i++) {
		rcs = &rcf->sections[i];
		if (debug_enable) {
			serial_puts("\n");
			serial_puts("process seg:");
			serial_put_hex(i, 8);
			serial_puts(", section index:");
			serial_put_hex(rcs->section_index, 8);
			serial_puts(", phy_addr:");
			serial_put_hex((unsigned long)rcs->phy_addr, 64);

			if (rcs->section_size == 0) {
				serial_puts(" Section size = 0, skip!\n");
				continue;
			}
		}

		rcsh = (struct ram_compress_section_header *)current_fp;
		memset(rcsh, 0, sz_rcsh);
		wrap_size += sz_rcsh;
		switch (rcs->compress_type) {
		case RAM_COMPRESS_SET:
			rcsh->section_index = rcs->section_index;
			rcsh->raw_size      = rcs->section_size;
			rcsh->compress_type = rcs->compress_type;
			/*
			 * fill up certain region with same value (in byte)
			 */
			rcsh->set_value     = rcs->set_value;
			rcsh->zip_size      = sz_rcsh;
			serial_puts(" type: method:RAM_COMPRESS_SET to 0\n");
			break;

		case RAM_COMPRESS_COPY:
			/*
			 * no compression, just simple mem to mem copy
			 * Can memcpy handle mem overlay case???
			 */
			//memcpy((current_fp + sz_rcsh), rcs->phy_addr,rcs->section_size);
			if (rcs->copy_dest_addr != 0) {
				serial_puts(" type: RAM_COMPRESS_COPY");
				memcpy((current_fp + sz_rcsh), rcs->copy_dest_addr, rcs->section_size);
			}
			rcsh->section_index   = rcs->section_index;
			rcsh->raw_size        = rcs->section_size;
			rcsh->compress_type   = rcs->compress_type;
			rcsh->zip_size        = rcs->section_size + sz_rcsh;
			break;
			/* data was copy to anther addr in bl2 stage.*/
			//rcs->phy_addr = rcs->copy_dest_addr;

		case RAM_COMPRESS_NORMAL:
			/*
			 * need to perform compression on this mem region
			 * build up compress request
			 */
			if (rcs->copy_dest_addr != 0) {
				/* data was copy to anther addr in bl2 stage.*/
				serial_puts(" method:RAM_COMPRESS_COPY ");
				rcs->phy_addr = rcs->copy_dest_addr;
			}
			if (!i)
				wrap_size += sz_rcfh;

			if (debug_enable) {
				serial_puts(", wrap_size:");
				serial_put_hex(wrap_size, 32);
				serial_puts("\n");
			}

			rci.output_fp = current_fp + sz_rcsh;
			ret = zip_one_section(&rci, rcs, wrap_size,
					      rcf->full_memsize);
			if (ret < 0) {
				if (debug_enable) {
					unsigned long base;

					base = (unsigned long)rcs->phy_addr;
					serial_puts("compress:");
					serial_put_hex(base, 32);
					serial_puts(" size:");
					serial_put_hex(rcs->section_size, 32);
					serial_puts(" ret:");
					serial_put_hex(ret, 32);
					serial_puts(" failed\n");
				}
				/*
				 * can retry another start physical address if
				 * first compress failed
				 */
				if (ret == NEED_RETRY && !i)
					return ret;
				return ECOMPRESS_FAILE;
			}
			/*
			 * We should NOT modify the region until it is
			 * compressed. Otherwise, it will corrupt the original
			 * content if start_phyaddr == store_phy_addr
			 */
			rcsh->section_index = rcs->section_index;
			rcsh->raw_size      = rcs->section_size;
			rcsh->compress_type = rcs->compress_type;
			rcsh->set_value     = ret;
			rcsh->zip_size      = sz_rcsh + rci.curr_zip_size;
			break;

		default:
			if (debug_enable) {
				serial_puts("unknown compress type:");
				serial_put_hex(rcs->compress_type, 32);
			}
			return ECOMPRESS_FAILE;
		}

		//if (debug_enable)
		//	serial_puts("\n");
		/*
		 * make sure each segment starts with 64bit aligned address
		 */
		rcsh->zip_size = ALIGN(rcsh->zip_size, 8);

		/*
		 * ready to move to next segment
		 */
		current_fp          += rcsh->zip_size;
		rci.total_zip_size   = current_fp - ramfile_base;
		rci.total_processed += rcs->section_size;
		if (debug_enable) {
			serial_puts("compress orig:");
			serial_put_hex(rcs->section_size, 32);
			serial_puts(" to size:");
			serial_put_hex(rcsh->zip_size, 32);
			serial_puts(" done!\n");
		}

		/* fix up DMA-copy on panic */
		if (i == 1 && rcs->phy_addr != 0x0 &&
			rcs->compress_type == RAM_COMPRESS_NORMAL &&
			rcs->phy_addr < rcf->store_phy_addr) {
			memset(rcs->phy_addr, 0, rcs->section_size);
			serial_puts("memset Panic-DMA-copy area, addr=0x");
			serial_put_hex((unsigned long)rcs->phy_addr, 32);
			serial_puts(", size=0x");
			serial_put_hex(rcs->section_size, 32);
			serial_puts("\n");
		}

		/* update progress bar */
		run_callback(rci.rcwi->progress_update,
			     rci.total_processed,
			     rcf->full_memsize);
	}

	/* setup the compress file head */
	memset(ramfile_base, 0, sz_rcfh);
	rcfh = (struct ram_compress_file_header *)ramfile_base;
	memcpy(rcfh->ram_compress_tag, COMPRESS_TAG_HEAD, COMPRESS_TAG_SIZE);
	rcfh->section_count = rcf->section_count;
	rcfh->file_size     = current_fp - ramfile_base + COMPRESS_TAG_SIZE;

	/* add tail signature */
	memset(current_fp, 0, COMPRESS_TAG_SIZE);
	memcpy(current_fp, COMPRESS_TAG_TAIL, COMPRESS_TAG_SIZE);

	return rcfh->file_size;
}

void watchdog_ping(void)
{
	//serial_puts("watchdog_ping\n");
}

void print_process(unsigned long processed, unsigned long total)
{
	//serial_puts("print_process\n");
}

#ifdef CONFIG_ENABLE_DUMP
static void dump_info(unsigned long addr, unsigned long size, const char *info)
{
	serial_puts("\ndump ");
	serial_puts(info);
	serial_puts(" [0x");
	serial_put_hex(addr, 32);
	serial_puts("]:");
	for (unsigned long i = 0; i < size; i += 4) {
		if (0 == (i % 32)) {
			serial_puts("\n[0x");
			serial_put_hex(addr + i, 32);
			serial_puts("] ");
		}
		serial_puts("0x");
		serial_put_hex(readl(addr + i), 32);
		serial_puts(" ");
	}
	serial_puts("\n\n");
}
#endif /* CONFIG_ENABLE_DUMP */

void print_acs_ramdump_para(struct ram_compress_full *rcf)
{
#ifdef CONFIG_ENABLE_DUMP
	dump_info((unsigned long)rcf, sizeof(struct ram_compress_full), "RCF INFO:");
	serial_puts("\n[ACS] mdump rcf ------------\n");
	serial_puts("rcf addr: 0x");
	serial_put_hex((unsigned long)rcf, 32);
	serial_puts(", store_phy_addr: 0x");
	serial_put_hex((unsigned long)rcf->store_phy_addr, 64);
	serial_puts(", full_memsize: 0x");
	serial_put_hex((unsigned long)rcf->full_memsize, 64);
	serial_puts(", section_count: ");
	serial_put_dec((unsigned int)rcf->section_count);
	serial_puts("\n\n");
#endif /* CONFIG_ENABLE_DUMP */
}

unsigned int get_reboot_mode(void)
{
	uint32_t reboot_mode_val = ((readl(REG_MDUMP_REBOOT_MODE) >> 12) & 0xf);
	return reboot_mode_val;
}

int check_reboot_reason(unsigned long *mem_size)
{
	int reboot_reason;
	unsigned long cfg;

	/* dump when kernel panic or watch dog */
	reboot_reason = get_reboot_mode();
	serial_puts("reboot reason: 0x");
	serial_put_hex(reboot_reason, 8);
	serial_puts("\n");

	/*
	 * using sticky register to save memory config and boot status in kernel
	 */
	cfg = readl(REG_MDUMP_CPUBOOT_STATUS);
	serial_puts("CFG:0x");
	serial_put_hex(cfg, 32);
	serial_puts("\n");

	if (!(cfg & AMLOGIC_KERNEL_BOOTED))
		return 0;

	unsigned long nTotal = cfg & (AMLOGIC_USERAM_MASK & ~RAMDUMP_STICKY_DMA_MASK);
	*mem_size = (((nTotal - 1) / 64 + 1) * 64) << 20;
	serial_puts("nTotal:0x");
	serial_put_hex(nTotal, 16);
	serial_puts(", mem size:0x");
	serial_put_hex(*mem_size, 64);
	serial_puts("\n");

	switch (reboot_reason) {
	case AMLOGIC_KERNEL_PANIC:
	case AMLOGIC_WATCHDOG_REBOOT:
		break;
	default:
		reboot_reason = 0;
		break;
	}
	return reboot_reason;
}

void calculate_ramdump_md5(u64 ramdump_base, u64 ramdump_size)
{
	static const char hex_table[] = "0123456789abcdef";
	int i;

	serial_puts("\n[debug] get RAMDUMP md5sum: ");

	/* calculate raw md5 */
	md5((unsigned char *)ramdump_base, ramdump_size, md5_hex);

	/* convert md5 to hex string (no sprintf) */
	for (i = 0; i < MD5_DIGEST_LENGTH; i++) {
		md5_str[i * 2]     = hex_table[(md5_hex[i] >> 4) & 0xF];
		md5_str[i * 2 + 1] = hex_table[md5_hex[i] & 0xF];
	}
	md5_str[MD5_DIGEST_LENGTH * 2] = '\0';

	serial_puts(md5_str);
	serial_puts("\n");

	/* save to BL33Z area */
	memcpy((void *)MD5_BL33Z_RAMDUMP_STR,
	       md5_str,
	       MD5_DIGEST_LENGTH * 2 + 1);
}

void fix_up_big_store_addr(unsigned long addr, unsigned long size)
{
	unsigned long addr_tmp, size_tmp;

	serial_puts("compress size:0x");
	serial_put_hex(size, 32);
	serial_puts("\n");
	if (size > 0) {
		/* Calculate md5sum of crash file before updating ramdump_base register */
		calculate_ramdump_md5(addr, size);
		/*
		 * ramdump_base(store_addr) register can only hold a 32-bit value.
		 * Update the handling to support physical addresses above 4GB.
		 */
		if (addr >= REG_SPACE_END_ADDR) {
			/* real size = size[31:0] + addr[6:0]<<32, size should be less than 128G. */
			size_tmp = size & 0xffffffff;
			/* real addr = addr[31:8]<<8, addr should be aligned with 256B at least. */
			addr_tmp = ((addr >> 8) & 0xffffff00) | REG_BIG_ADDR_FLAG | (size >> 32);
			serial_puts("\n[debug] addr_tmp:0x");
			serial_put_hex(addr_tmp, 40);
			serial_puts(", size_tmp:0x");
			serial_put_hex(size_tmp, 40);
			serial_puts("\n");
		} else {
			/* if addr < 4G, then size < 4G */
			addr_tmp = addr;
			size_tmp = size;
		}
		serial_puts("\n==> RAM COMPRESS OK, ADDR:0x");
		serial_put_hex(addr, 64);
		serial_puts(", SIZE:0x");
		serial_put_hex(size, 64);
		serial_puts("\n");
	} else {
		addr_tmp = 0;
		size_tmp = 0;
		serial_puts("\n==> RAM COMPRESS Failed, set 0.\n");
	}

	writel(addr_tmp, REG_MDUMP_COMPRESS_BASE);
	writel(size_tmp, REG_MDUMP_COMPRESS_SIZE);
#ifdef CONFIG_ENABLE_DUMP
	dump_info(addr_tmp, 0x80, "bl31 check COMPRESS DATA");
#endif
}

static struct ram_compress_work_info rcwi = {
	.progress_update      = NULL,
	.hear_beat            = NULL,
	.temp_work_buffer     = (void *)CONFIG_RAMDUMP_TMPWORK_ADDR,
	.temp_output_buffer   = (void *)CONFIG_RAMDUMP_TMPOUT_ADDR,
	.work_buffer_size     = CONFIG_RAMDUMP_TMPWORK_SIZE,
	.output_buffer_size   = CONFIG_RAMDUMP_TMPOUT_SIZE,
	.max_zip_section_size = 32 * SZ_1M,
};

static void fix_up_ddr_size(struct ram_compress_full *rcf,
			    unsigned long size)
{
	unsigned int ddr_hole_count = 1;

	if (size <= CONFIG_DDR_SIZE_128MB) {
		/* 0 ~ 128MB, use 5 sections */
		serial_puts("ddr size range 0: 0 ~ 128MB\n");
		rcf->store_phy_addr = (void *)CONFIG_128MB_COMPRESS_ADDR;
		rcf->full_memsize   = size;
		rcf->sections[0].phy_addr = (void *)CONFIG_128MB_COMPRESS_ADDR;
		rcf->sections[0].section_size = size - CONFIG_128MB_COMPRESS_ADDR;
		rcf->sections[3].phy_addr = (void *)0x2000000;
		rcf->sections[3].section_size = 0x200000;
		rcf->sections[2].section_size = (unsigned long)rcf->sections[3].phy_addr -
						(unsigned long)rcf->sections[2].phy_addr;
		rcf->sections[4].phy_addr = (void *)((unsigned long)rcf->sections[3].phy_addr + 0x200000);
		rcf->sections[4].section_size = CONFIG_128MB_COMPRESS_ADDR - (unsigned long)rcf->sections[4].phy_addr;
		rcf->sections[5].section_size = 0;
		rcf->sections[6].section_size = 0;
	} else if (size <= CONFIG_DDR_SIZE_256MB) {
		/* 0 ~ 256MB, use 5 sections */
		serial_puts("ddr size range 0: 0 ~ 256MB\n");
		rcf->store_phy_addr = (void *)CONFIG_256MB_COMPRESS_ADDR;
		rcf->full_memsize   = size;
		rcf->sections[0].phy_addr = (void *)CONFIG_256MB_COMPRESS_ADDR;
		rcf->sections[0].section_size = size - CONFIG_256MB_COMPRESS_ADDR;
		rcf->sections[3].section_size = 0x200000;
		rcf->sections[4].phy_addr = (void *)((unsigned long)rcf->sections[3].phy_addr + 0x200000);
		rcf->sections[4].section_size = CONFIG_256MB_COMPRESS_ADDR - (unsigned long)rcf->sections[4].phy_addr;
		rcf->sections[5].section_size = 0;
		rcf->sections[6].section_size = 0;
	} else if (size < CONFIG_DDR_SIZE_RANGE1) {
		/* 0 ~ 3.5G, use 5 sections */
		serial_puts("ddr size range 1: 0 ~ 3.5G\n");
#if defined(SOC_C4) || defined(SOC_C5)
		/*
		 * On C4/C5, BL32 reserved memory is located below 256MB.
		 * Set compression physical address beyond the 256MB boundary.
		 */
		rcf->store_phy_addr = (void *)CONFIG_COMPRESS_AFTER_256MB;
#else
		rcf->store_phy_addr = (void *)CONFIG_SMALL_COMPRESS_ADDR;
#endif
		rcf->full_memsize   = size;
		rcf->sections[0].phy_addr = rcf->store_phy_addr;
		rcf->sections[0].section_size = size - (unsigned long)rcf->sections[0].phy_addr;
		rcf->sections[5].section_size = 0;
		rcf->sections[6].section_size = 0;
	} else if (size < CONFIG_DDR_SIZE_RANGE3) {
		/* 3.5G ~ 7.0G, use 7 sections */
		serial_puts("ddr size range 2: 3.5 ~ 7.0G\n");
		rcf->store_phy_addr = (void *)CONFIG_SMALL_COMPRESS_ADDR;
		rcf->full_memsize   = size + REG_SPACE_RANGE_SIZE;
		rcf->store_phy_addr = rcf->store_phy_addr;
		rcf->sections[0].section_size = REG_SPACE_START_ADDR - CONFIG_SMALL_COMPRESS_ADDR;
		rcf->sections[5].section_size = REG_SPACE_RANGE_SIZE;
		rcf->sections[6].section_size = rcf->full_memsize - CONFIG_BIG_COMPRESS_ADDR;
	} else {
		/* > 7.0G ~, use 7 sections */
		serial_puts("ddr size range 3: > 7.0G\n");
#ifdef SYSCTRL_CHIP_ID
		if ((readl((void __iomem *)SYSCTRL_CHIP_ID) & 0xFF) == 0x36) {
			ddr_hole_count = 2;
			serial_puts("Info: T7c have 2 ddr holes.\n");
		}
#endif
		/* 8GB DDR layout:
		 * 1 holes: 3.5G + 0.5G + 4.5G = 8.5GB
		 * 2 holes: 3.5G + 0.5G + 3.5G + 0.5G + 1G = 9GB (only for T7C)
		 */
		rcf->full_memsize   = size + REG_SPACE_RANGE_SIZE * ddr_hole_count;
		rcf->store_phy_addr = (void *)CONFIG_BIG_COMPRESS_ADDR;
		// overwrite rcf->sections[0] to index 7
		rcf->sections[0].phy_addr       = (void *)CONFIG_SECTION7_ADDR;
		rcf->sections[0].section_size   = rcf->full_memsize - CONFIG_BIG_COMPRESS_ADDR;
		rcf->sections[0].section_index  = 7;
		rcf->sections[0].compress_type  = RAM_COMPRESS_NORMAL;
		rcf->sections[0].copy_dest_addr = (void *)0;
		// overwrite rcf->sections[6] to index 5
		rcf->sections[6].phy_addr       = (void *)CONFIG_SECTION5_ADDR;
		rcf->sections[6].section_size   = CONFIG_SECTION5_SIZE;
		rcf->sections[6].section_index  = 5;
		rcf->sections[6].compress_type  = RAM_COMPRESS_NORMAL;
		rcf->sections[6].copy_dest_addr = (void *)0;
	}

	if (debug_enable) {
		serial_puts("Fix up store_phy_addr:0x");
		serial_put_hex((unsigned long)rcf->store_phy_addr, 64);
		serial_puts(", first segment size:0x");
		serial_put_hex(rcf->sections[0].section_size, 64);
		serial_puts("\n");
	}
}

static void get_bl3x_secure_meminfo(void)
{
#ifdef REG_MDUMP_RSVMEM_SIZE
	unsigned int data = 0;
	unsigned int bl31_rsvmem_size = 0;
	unsigned int bl32_rsvmem_size = 0;
	unsigned int bl31_rsvmem_start = 0;
	unsigned int bl32_rsvmem_start = 0;

	data = readl(REG_MDUMP_RSVMEM_SIZE);
	/* workaround for bl3x size */
	if ((data >> 16) & 0xff) {
		bl31_rsvmem_size =  ((data & 0xffff0000) >> 16) << 16;
		bl32_rsvmem_size =  (data & 0x0000ffff) << 16;
	} else {
		bl31_rsvmem_size =  ((data & 0xffff0000) >> 16) << 10;
		bl32_rsvmem_size =  (data & 0x0000ffff) << 10;
	}
	bl31_rsvmem_start = readl(REG_MDUMP_RSVMEM_BL31_START);
	bl32_rsvmem_start = readl(REG_MDUMP_RSVMEM_BL32_START);

	serial_puts("bl31 addr:0x");
	serial_put_hex(bl31_rsvmem_start, 32);
	serial_puts(", size:0x");
	serial_put_hex(bl31_rsvmem_size, 32);
	serial_puts("; bl32 addr:0x");
	serial_put_hex(bl32_rsvmem_start, 32);
	serial_puts(", size:0x");
	serial_put_hex(bl32_rsvmem_size, 32);
	serial_puts("+1MB\n");
	bl3x_secure_start = bl31_rsvmem_start;
	if (bl32_rsvmem_start) {
		bl3x_secure_end = bl32_rsvmem_start + bl32_rsvmem_size + 0x100000;
	} else {
		bl3x_secure_end = bl31_rsvmem_start
				+ bl31_rsvmem_size + bl32_rsvmem_size + 0x100000;
	}
#else
	bl3x_secure_start = 0;
	bl3x_secure_end = 0;
#endif
}

static int fix_up_bl32_size(struct ram_compress_full *rcf)
{
#ifdef REG_MDUMP_RSVMEM_SIZE
	if (bl3x_secure_end > (unsigned long)rcf->store_phy_addr) {
		serial_puts("Err: bl3x secure region conflicts with ramdump. exit.\n");
		return -1;
	}
	rcf->sections[3].phy_addr = (void *)(unsigned long)bl3x_secure_start;
	rcf->sections[2].section_size =
				(unsigned long)(rcf->sections[3].phy_addr) -
				(unsigned long)(rcf->sections[2].phy_addr);
	rcf->sections[4].phy_addr = (void *)(unsigned long)bl3x_secure_end;
	rcf->sections[3].section_size = (unsigned long)(rcf->sections[4].phy_addr)
				- (unsigned long)(rcf->sections[3].phy_addr);
#else
	serial_puts("REG_RSVMEM_SIZE is not defined. set bl31 bl32 size = 0.\n");
	rcf->sections[3].section_size = 0;
	rcf->sections[4].phy_addr = rcf->sections[3].phy_addr;
#endif
	if ((unsigned long)rcf->store_phy_addr < CONFIG_BIG_COMPRESS_ADDR) {
		rcf->sections[4].section_size =
				(unsigned long)(rcf->sections[0].phy_addr) -
				(unsigned long)(rcf->sections[4].phy_addr);
	} else {
		serial_puts("Big DDR: section[0] moved to section[6]\n");
		rcf->sections[4].section_size =
				(unsigned long)(rcf->sections[6].phy_addr) -
				(unsigned long)(rcf->sections[4].phy_addr);
	}

	if (debug_enable) {
		serial_puts("Fix up sections[3].phy_addr:0x");
		serial_put_hex((unsigned long)(rcf->sections[3].phy_addr), 32);
		serial_puts(", size:0x:");
		serial_put_hex(rcf->sections[3].section_size, 32);
		serial_puts("; sections[4].phy_addr:0x:");
		serial_put_hex((unsigned long)rcf->sections[4].phy_addr, 32);
		serial_puts(", size:0x:");
		serial_put_hex(rcf->sections[4].section_size, 32);
		serial_puts(".\n");
	}
	return 0;
}

static int fix_up_panic_dma_copy(struct ram_compress_full *rcf)
{
	unsigned long cfg;

	cfg = readl(REG_MDUMP_CPUBOOT_STATUS) & RAMDUMP_STICKY_DMA_MASK;
	if (cfg) {
		serial_puts("Fix up DMA-copy sections[1].phy_addr: 0x");
		serial_put_hex(cfg * RAMDUMP_DMA_ALIGNED_4MB, 32);
		serial_puts(" (0x");
		serial_put_hex(cfg, 8);
		serial_puts(")\n");
		rcf->sections[1].phy_addr = (void *)(cfg * RAMDUMP_DMA_ALIGNED_4MB);
		rcf->sections[1].compress_type = RAM_COMPRESS_NORMAL;
	}

	return 0;
}

static void find_adj(struct ram_compress_full     *rcf,
		     struct ram_compress_section **adj_seg,
		     struct ram_compress_section **first_seg)
{
	int i;
	unsigned long start_addr;
	unsigned long end_addr;
	unsigned long tmp;

	start_addr = (unsigned long)rcf->store_phy_addr;
	for (i = 0; i < rcf->section_count; i++) {
		tmp      = (unsigned long)rcf->sections[i].phy_addr;
		end_addr = rcf->sections[i].section_size + tmp;
		if (tmp  == start_addr) {
			*first_seg = &rcf->sections[i];
			if (debug_enable) {
				serial_puts("First seg:0x");
				serial_put_hex((unsigned long)*first_seg, 32);
				serial_puts("\n");
			}
		}
		if (end_addr == start_addr) {
			*adj_seg = &rcf->sections[i];
			if (debug_enable) {
				serial_puts("Adj seg:0x");
				serial_put_hex((unsigned long)*adj_seg, 32);
				serial_puts("\n");
			}
		}
	}
}

static void try_other_addr(struct ram_compress_full    *rcf,
			   struct ram_compress_section *adj_seg,
			   struct ram_compress_section *first_seg,
			   int retry)
{
	unsigned long start_addr;

	start_addr = (unsigned long)rcf->store_phy_addr;
	start_addr += RETRY_STEP;

	rcf->store_phy_addr = (void *)start_addr;
	first_seg->phy_addr = (void *)start_addr;
	first_seg->section_size -= RETRY_STEP;
	adj_seg->section_size   += RETRY_STEP;

	if (debug_enable) {
		serial_puts("Try other start addr:0x");
		serial_put_hex(start_addr, 32);
		serial_puts(", retry:0x");
		serial_put_hex(retry, 8);
		serial_puts("\n");
	}
}

unsigned long ramdump_compress_all(struct ram_compress_full *rcf,
			 void *arg,
			 unsigned long flag,
			 unsigned long ctrl,
			 unsigned long size)
{
	unsigned long ret = 0, retry = 0;

	unsigned long rc = 0;
	struct ram_compress_section *adj_sec   = NULL;
	struct ram_compress_section *first_sec = NULL;

	if (debug_enable) {
		serial_puts("\n[RAM DUMP], DDR SIZE:0x");
		serial_put_hex(size, 64);
		serial_puts("\n");
	}
	/* update rcf with size */
	if (size && size != rcf->full_memsize) {
		serial_puts("fix_up_ddr_size.\n");
		fix_up_ddr_size(rcf, size);
	}
	/* update rcf with rsvmem bl31/bl32 */
	if (fix_up_bl32_size(rcf) < 0)
		return -1;
	/* update rcf 0-24MB area with DMA-copy addr. */
	fix_up_panic_dma_copy(rcf);
	/* these parameters are not configured by bl33 */
	serial_puts("rcf->full_memsize: 0x");
	serial_put_hex((unsigned long)(rcf->full_memsize), 64);
	serial_puts("\n");
	serial_puts("find_adj.\n");
	find_adj(rcf, &adj_sec, &first_sec);
	while (retry < MAX_RETRY) {
		serial_puts("run ram_compress_all, retry: 0x");
		serial_put_hex((unsigned int)retry, 32);
		serial_puts("\n");
		rc = ram_compress_all(rcf, &rcwi);
		if (rc != NEED_RETRY)
			break;
		if (!first_sec || !adj_sec)
			break;
		serial_puts("try_other_addr.\n");
		try_other_addr(rcf, adj_sec, first_sec, retry);
		retry++;
	}

	if (rc > 0)
		ret = rc;
	else {
		if (debug_enable) {
			serial_puts("compress failed:");
			serial_put_hex(rc, 32);
			serial_puts("\n");
		}
	}

	return ret;
}

static int ramdump_save_ddr_md5_info(unsigned long ddr_size,
						unsigned int block_size,
						unsigned int *store_addr,
						char *stage_info)
{
	unsigned int i, j;
	unsigned int total_size, blk_uint_num;
	unsigned int *src_addr = (unsigned int *)0x0;
	unsigned long sum = 0;
	uintptr_t addr_ptr;
	unsigned int skip1_start, skip2_start;
	unsigned int skip1_end, skip2_end;
	struct rammd5_info_t *md5_info;

	/* Max check size is 3.5GB */
	total_size = ddr_size > 0xe0000000 ? 0xe0000000 : ddr_size;

	/* set ddr md5 skip area */
#ifdef MD5_SKIP_UBOOT_END
	skip1_start	= MD5_SKIP_UBOOT_START;
	skip1_end	= MD5_SKIP_UBOOT_END;
#else
	skip1_start	= 0;
	skip1_end	= 0x01800000;
#endif

#ifdef REG_MDUMP_RSVMEM_SIZE
	skip2_start	= bl3x_secure_start;
	skip2_end	= bl3x_secure_end;
#else
	serial_puts("ramdump md5 use default bl32 size.\n");
	skip2_start	= 0x05000000;
	skip2_end	= 0x08400000;
#endif
	serial_puts("ramdump md5sum skip: 0x");
	serial_put_hex(skip1_start, 32);
	serial_puts("~0x");
	serial_put_hex(skip1_end, 32);
	serial_puts(", 0x");
	serial_put_hex(skip2_start, 32);
	serial_puts("~0x");
	serial_put_hex(skip2_end, 32);
	serial_puts("\n");

	md5_info = (struct rammd5_info_t *)store_addr;
	memcpy(md5_info->magic, MD5_MAGIC, sizeof(MD5_MAGIC));
	memcpy(md5_info->stage, stage_info, sizeof(md5_info->stage));
	md5_info->block_size = block_size;
	md5_info->ddr_size = ddr_size;
	md5_info->area1_start = skip1_start;
	md5_info->area1_end = skip1_end;
	md5_info->area2_start = skip2_start;
	md5_info->area2_end = skip2_end;

	store_addr += sizeof(struct rammd5_info_t) / sizeof(unsigned int);
	blk_uint_num = block_size / sizeof(unsigned int);
	for (i = 0; i < (total_size / block_size - 1); i++) {
		for (j = 0, sum = 0; j < blk_uint_num; j++) {
			addr_ptr = (uintptr_t)&src_addr[i * blk_uint_num + j];
			if ((addr_ptr >= skip1_start && addr_ptr < skip1_end) ||
				(addr_ptr >= skip2_start && addr_ptr < skip2_end))
				sum += 0;
			else
				sum += src_addr[i * blk_uint_num + j];
		}
		*store_addr = (unsigned int)(sum & 0xFFFFFFFF);
		store_addr++;
	}

	serial_puts("ramdump save md5sum in BL33Z ok.\n");

	return 0;
}

/*******************************************************************************
 * The only thing to do in BL2 is to load further images and pass control to
 * BL31. The memory occupied by BL2 will be reclaimed by BL3_x stages. BL2 runs
 * entirely in S-EL1. Since arm standard c libraries are not PIC, printf et al
 * are not available. We rely on assertions to signal error conditions
 ******************************************************************************/
void aml_ramdump_compress(struct ram_compress_full *rcf,
	       void *arg, unsigned long flag, unsigned long ctrl)
{
	unsigned long ret = 0;
	unsigned long size = 0;

	ret = check_reboot_reason(&size); /* AMLOGIC_WATCHDOG_REBOOT && AMLOGIC_KERNEL_PANIC */
	if ((ret != 0) && size) {
		watchdog_disable();
		serial_puts("aml log : watch dog is disabled!\n");
		serial_puts("STACK ADDR:0x");
		serial_put_hex(PLATFORM_STACK_TOP, 32);
		serial_puts("\n");

		/* show args */
		print_acs_ramdump_para(rcf);
		if (rcf->section_count != CONFIG_COMPRESS_SECTION) {
			serial_puts("rcf error! exit!\n");
			return;
		}

		get_bl2e_mmu_state();

		serial_puts("DDR compress in 3 seconds ...\n\n");
		_udelay(3000000);

		serial_puts("timer start.\n");
		timer_start();
		enable_caches(size);

		get_bl3x_secure_meminfo();
		ramdump_save_ddr_md5_info(size, MD5_BLOCK_SIZE,
					(unsigned int *)MD5_BL33Z_1_BASE_ADDR, "BL33Z-1");

		if (0) {
			serial_puts("compress start, get SCTLR_EL2:0x");
			serial_put_hex((unsigned long)__asm_get_sctlr(), 32);
			serial_puts("\n");
		}

		ret = ramdump_compress_all(rcf, arg, flag, ctrl, size);
		if (ret > 0)
			fix_up_big_store_addr((unsigned long)rcf->store_phy_addr, ret);

		ramdump_save_ddr_md5_info(size, MD5_BLOCK_SIZE,
					(unsigned int *)MD5_BL33Z_2_BASE_ADDR, "BL33Z-2");

		disable_caches();
		enable_icache();
		timer_end("\nMEM DUMP USED");

		set_bl2e_mmu_state();

		if (0) {
			serial_puts("\ncompress end, get SCTLR_EL2:0x");
			serial_put_hex((unsigned long)__asm_get_sctlr(), 32);
			serial_puts("\n");
		}
	} else {
		serial_puts("normal boot.\n");
	}
}
