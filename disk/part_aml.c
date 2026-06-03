// SPDX-License-Identifier: GPL-2.0+
/*
 * Amlogic logical partition table support.
 *
 * This exposes the in-memory Amlogic partition table through U-Boot's
 * generic partition API. It does not write an on-disk AML partition table.
 */

#include <blk.h>
#include <mmc.h>
#include <part.h>
#include <stdio.h>
#include <string.h>

#include <amlogic/emmc_partitions.h>

extern int get_part_info_from_tbl(struct blk_desc *desc, int part,
				  struct disk_partition *info);

static int aml_part_init_in_progress;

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

	if (!part_get_info_aml(desc, 1, &info))
		return 0;

	if (aml_part_init_in_progress)
		return -1;

	mmc = find_mmc_device(desc->devnum);
	if (!mmc || mmc_get_blk_desc(mmc) != desc)
		return -1;

	aml_part_init_in_progress = 1;
	mmc_device_init(mmc);
	aml_part_init_in_progress = 0;

	return part_get_info_aml(desc, 1, &info);
}

U_BOOT_PART_TYPE(aml) = {
	.name		= "AML",
	.part_type	= PART_TYPE_AML,
	.max_entries	= MAX_MMC_PART_NUM,
	.get_info	= part_get_info_ptr(part_get_info_aml),
	.print		= part_print_ptr(part_print_aml),
	.test		= part_test_aml,
};
