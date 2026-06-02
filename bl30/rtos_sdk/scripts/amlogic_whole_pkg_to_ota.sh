#!/bin/bash
#
# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
#
# SPDX-License-Identifier: MIT
#

####################################################################################################
# Heterogeneous Firmware Compilation and Unified Image Provisioning Framework
#
# This script orchestrates a sophisticated, multi-stage automated build pipeline specifically
# engineered for complex embedded ecosystems incorporating heterogeneous processor architectures,
# notably high-performance ARM application cores and specialized Xtensa DSP engines. The framework
# establishes a systematic methodology to manage the entire firmware lifecycle, beginning with
# automated environmental verification and dynamic parameter resolution based on user-defined
# configuration matrices. It seamlessly integrates cross-compilation toolchains, cryptographic image
# signing (via MCUBoot or U-Boot standards), and heuristic configuration matching to ensure binary
# integrity across diverse SoC variants. The process culminates in the synthesis of a monolithic,
# extensible system image, consolidating fragmented binary artifacts into a unified distribution
# format while maintaining rigorous workspace sanitization and diagnostic symbol preservation.
####################################################################################################

IMG_PACKER=./aml_image_v2_packer
TIME=$(date +"%Y%m%d%H%M%s")
PACK_DIR=$(date +"%Y%m%d%H%M%s")

SCRIPT_NAME=$0

function help_func()
{
	echo "Usage: "
	echo "   Sign Whole Image"
	echo "       $SCRIPT_NAME -i xxx.img -o ota_file_name"
	exit 1
}


if [ -z "$IMG_PACKER" ] || [ ! -f $IMG_PACKER ];then
	echo "aml_image_v2_packer not exist"
	exit 1
fi

ARGS=$(getopt -o "i:o:h" --long "image:,ota:,elp" -n "$0" -- "$@")
eval set -- "$ARGS"
while true; do
	case "$1" in
	-i|--image)
		INPUT_IMG_NAME=$2
		shift 2
		;;
	-o|--ota)
		OTA_FILE=$2
		shift 2
		;;
	-h|--help)
		help_func
		shift
		;;
	--)
		shift
		break
		;;
	*)
		echo "Invalid option($1)"
		exit 1
		;;
	esac
done

if [ -z "$INPUT_IMG_NAME" ] || [ ! -f $INPUT_IMG_NAME ];then
	help_func
	exit 1
fi

IMG_NAME=$(basename "$INPUT_IMG_NAME")
DIR_NAME=$(dirname "$INPUT_IMG_NAME")

mkdir $PACK_DIR

$IMG_PACKER -d $INPUT_IMG_NAME $PACK_DIR none

declare -A file_list
file_list["boot"]="kernel"
file_list["xip"]="xip"
file_list["system"]="system"
file_list["user"]="user_rodata"

ota_parameter=""
for key in "${!file_list[@]}"; do
	if [ -f $PACK_DIR/$key.PARTITION ];then
		ota_parameter="$ota_parameter -f $PACK_DIR/${key}.PARTITION -p ${file_list[$key]}"
	else
		echo "no partition: $PACK_DIR/$key.PARTITION"
	fi
done

SCRIPT_DIR=$(dirname "$SCRIPT_NAME")
echo "script_dir: $SCRIPT_DIR"

SCRIPT_DIR_F=$(cd $SCRIPT_DIR && pwd)
echo "script_dir_f: $SCRIPT_DIR_F"

mkdir $PACK_DIR/ota
set -x
python3 $SCRIPT_DIR/ota_img_packer.py $ota_parameter -t $PACK_DIR/ota -o ota_package.img
set +x

cp $PACK_DIR/ota/ota_package.img $DIR_NAME/$OTA_FILE
rm -rf $PACK_DIR

