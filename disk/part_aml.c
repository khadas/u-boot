// SPDX-License-Identifier: GPL-2.0+
/*
 * Amlogic logical partition table support.
 *
 * This exposes the in-memory Amlogic partition table through U-Boot's
 * generic partition API. It does not write an on-disk AML partition table.
 */

#include <blk.h>
#include <memalign.h>
#include <mmc.h>
#include <part.h>
#include <stdio.h>
#include <string.h>
#include <asm/unaligned.h>

#include <amlogic/emmc_partitions.h>

extern int get_part_info_from_tbl(struct blk_desc *desc, int part,
				  struct disk_partition *info);

static int aml_part_init_in_progress;

static int part_get_info_aml(struct blk_desc *desc, int part,
			     struct disk_partition *info);

#define AML_DOS_PART_TBL_OFFSET		0x1be
#define AML_DOS_PART_MAGIC_OFFSET	0x1fe
#define AML_DOS_PART_MAGIC0		0x55
#define AML_DOS_PART_MAGIC1		0xaa

struct aml_dos_partition {
	u8 boot_ind;
	u8 head;
	u8 sector;
	u8 cyl;
	u8 sys_ind;
	u8 end_head;
	u8 end_sector;
	u8 end_cyl;
	u8 start4[4];
	u8 size4[4];
};

static int aml_is_extended_part(u8 sys_ind)
{
	return sys_ind == 0x05 || sys_ind == 0x0f || sys_ind == 0x85;
}

static int aml_mbr_matches_table(struct blk_desc *desc)
{
	ALLOC_CACHE_ALIGN_BUFFER(u8, buffer, desc->blksz);
	struct aml_dos_partition *pt;
	int aml_part = 1;
	int matched = 0;
	int i;

	if (blk_dread(desc, 0, 1, (ulong *)buffer) != 1)
		return -1;

	if (buffer[AML_DOS_PART_MAGIC_OFFSET] != AML_DOS_PART_MAGIC0 ||
	    buffer[AML_DOS_PART_MAGIC_OFFSET + 1] != AML_DOS_PART_MAGIC1)
		return -1;

	pt = (struct aml_dos_partition *)(buffer + AML_DOS_PART_TBL_OFFSET);
	for (i = 0; i < 4; i++, pt++) {
		struct disk_partition info;
		lbaint_t start, size;

		if (pt->boot_ind != 0x00 && pt->boot_ind != 0x80)
			return -1;
		if (!pt->sys_ind)
			continue;
		if (aml_is_extended_part(pt->sys_ind))
			continue;

		if (part_get_info_aml(desc, aml_part, &info))
			return 0;

		start = get_unaligned_le32(pt->start4);
		size = get_unaligned_le32(pt->size4);
		if (info.start != start || info.size != size)
			return 0;

		aml_part++;
		matched++;
	}

	return matched ? 1 : -1;
}

static int part_get_info_aml(struct blk_desc *desc, int part,
			     struct disk_partition *info)
{
	int ret;

	if (!desc || desc->uclass_id != UCLASS_MMC || part < 1)
		return -1;

	ret = get_part_info_from_tbl(desc, part - 1, info);
	if (ret)
		return ret;

	if (!strcmp((const char *)info->name, "rootfs"))
		info->bootable = PART_BOOTABLE;

	return 0;
}

static void part_print_aml(struct blk_desc *desc)
{
	struct disk_partition info;
	int part = 1;

	if (part_get_info_aml(desc, part, &info)) {
		printf("** No Amlogic partition found on device %d **\n",
		       desc->devnum);
		return;
	}

	printf("Part   Start     Sect x Size Type  name\n");
	do {
		printf(" %02d " LBAFU " " LBAFU " %6lu %.32s %.32s\n",
		       part, info.start, info.size, info.blksz, info.type,
		       info.name);
		part++;
	} while (!part_get_info_aml(desc, part, &info));
}

static int part_test_aml(struct blk_desc *desc)
{
	struct disk_partition info;
	struct mmc *mmc;

	if (!desc || desc->uclass_id != UCLASS_MMC)
		return -1;

	mmc = find_mmc_device(desc->devnum);
	if (!mmc || mmc_get_blk_desc(mmc) != desc)
		return -1;

	if (mmc->has_init && !IS_MMC(mmc))
		return -1;

	if (!part_get_info_aml(desc, 1, &info))
		return aml_mbr_matches_table(desc) ? 0 : -1;

	if (aml_part_init_in_progress)
		return -1;

	aml_part_init_in_progress = 1;
	mmc_device_init(mmc);
	aml_part_init_in_progress = 0;

	if (mmc->has_init && !IS_MMC(mmc))
		return -1;

	if (part_get_info_aml(desc, 1, &info))
		return -1;

	return aml_mbr_matches_table(desc) ? 0 : -1;
}

U_BOOT_PART_TYPE(aml) = {
	.name		= "AML",
	.part_type	= PART_TYPE_AML,
	.max_entries	= MAX_MMC_PART_NUM,
	.get_info	= part_get_info_ptr(part_get_info_aml),
	.print		= part_print_ptr(part_print_aml),
	.test		= part_test_aml,
};
