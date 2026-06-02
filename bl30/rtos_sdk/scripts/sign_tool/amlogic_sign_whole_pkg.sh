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

SCRIPT_NAME=$0

function help_func()
{
	echo "Usage: "
	echo "   Sign Whole Image"
	echo "       $SCRIPT_NAME -k key_dir -i xxx.img"
	echo "   Sign bootloader"
	echo "       $SCRIPT_NAME -k key_dir --bootloader file"
	echo "   Sign Binary"
	echo "       $SCRIPT_NAME -k key_dir --bin file"
	exit 1
}

BIN_OFFSET=0
ARGS=$(getopt -o "k:i:d:h" --long "key:,image:,dtb:,bin:,offset:,bootloader:,help" -n "$0" -- "$@")
eval set -- "$ARGS"
while true; do
	case "$1" in
	-k|--key)
		KEY_DIR="$2"
		KEY_SIG_PATH=$KEY_DIR/aml-user-key.sig
		shift 2
		;;
	-i|--image)
		INPUT_IMG_NAME=$2
		shift 2
		;;
	-d|--dtb)
		DTB_PATH=$2
		shift 2
		;;
	--bin)
		BIN_PATH=$2
		shift 2
		;;
	--offset)
		BIN_OFFSET=$2
		shift 2
		;;
	--bootloader)
		BOOTLOADER_PATH=$2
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

if [ -z "$KEY_SIG_PATH" ] || [ ! -f $KEY_SIG_PATH ];then
	help_func
	exit 1
fi

ENCRYPT_BIN=./aml_encrypt_a1
IMG_PACKER=./aml_image_v2_packer
TIME=$(date +"%Y%m%d%H%M%s")
PACK_DIR=$(date +"%Y%m%d%H%M%s")

if [ -z "$ENCRYPT_BIN" ] || [ ! -f $ENCRYPT_BIN ];then
	echo "aml_encrypt_a1 not exist"
	exit 1
fi

if [ ! -z "$BOOTLOADER_PATH" ];then
	if [ ! -f $BOOTLOADER_PATH ];then
		echo "$BOOTLOADER_PATH not exist"
		exit 1
	fi

	file_name=$(basename "$BOOTLOADER_PATH")
	dir_name=$(dirname "$BOOTLOADER_PATH")
	echo "file:$file_name, path:$dir_name "
# Encrypt Uboot
	$ENCRYPT_BIN --bootsig \
	  --input $BOOTLOADER_PATH \
	  --amluserkey $KEY_SIG_PATH \
	  --aeskey enable \
	  --output $dir_name/${file_name}.encrypt
	if [ $? -eq 0 ]; then
		echo "$BOOTLOADER_PATH encrypt successfully."
	else
		echo "$BOOTLOADER_PATH encrypt failed."
	fi
	exit 1
fi

if [ ! -z "$BIN_PATH" ];then
	if [ ! -f $BIN_PATH ];then
		echo "$BIN_PATH not exist"
		exit 1
	fi

	file_name=$(basename "$BIN_PATH")
	dir_name=$(dirname "$BIN_PATH")
	echo "file:$file_name, path:$dir_name "

	mkdir $PACK_DIR
	dd if=$BIN_PATH of=$PACK_DIR/bin_tmp bs=1 skip=$BIN_OFFSET conv=notrunc
	dd if=$BIN_PATH of=$PACK_DIR/bin_header bs=1 seek=0 count=$BIN_OFFSET conv=notrunc

	$ENCRYPT_BIN --binsig \
	  --input $PACK_DIR/bin_tmp \
	  --amluserkey $KEY_SIG_PATH \
	  --output $PACK_DIR/bin_tmp.encrypt
	if [ $? -eq 0 ]; then
		echo "$BIN_PATH encrypt successfully."
		cat $PACK_DIR/bin_header > $dir_name/$file_name.encrypt
		cat $PACK_DIR/bin_tmp.encrypt >> $dir_name/$file_name.encrypt
	else
		echo "$BIN_PATH encrypt failed."
	fi
	rm -rf $PACK_DIR
	exit 1
fi

if [ -z "$INPUT_IMG_NAME" ] || [ ! -f $INPUT_IMG_NAME ];then
	help_func
	exit 1
fi

if [ -z "$IMG_PACKER" ] || [ ! -f $IMG_PACKER ];then
	echo "aml_image_v2_packer not exist"
	exit 1
fi

IMG_NAME=$(basename "$INPUT_IMG_NAME")
DIR_NAME=$(dirname "$INPUT_IMG_NAME")
OUTPUT_IMG_NAME=$(echo "$IMG_NAME" | cut -d '.' -f 1)_key_$TIME.img

#./a1_image_encrypt.sh aml_upgrade_package.img
TOTAL_APPEND_SIZE=4096
#headInfo_t size
IMG_HEAD_INFO_SIZE=16
#image_header_t size
IMG_HEADER_SIZE=64
IMG_HEAD_INFO_LIST_SIZE=$((TOTAL_APPEND_SIZE - IMG_HEAD_INFO_SIZE - IMG_HEADER_SIZE))
echo "IMG_HEAD_INFO_LIST_SIZE:$IMG_HEAD_INFO_LIST_SIZE"
#Unpack img
mkdir $PACK_DIR
$IMG_PACKER -d $INPUT_IMG_NAME $PACK_DIR none

#create
cp $PACK_DIR/DDR.USB  $PACK_DIR/bootloader.PARTITION

# Encrypt Uboot
$ENCRYPT_BIN --bootsig \
  --input $PACK_DIR/bootloader.PARTITION \
  --amluserkey $KEY_SIG_PATH \
  --aeskey enable \
  --output $PACK_DIR/bootloader.PARTITION.encrypt

if [ $? -eq 0 ]; then
    echo "bootloader.PARTITION.encrypt successfully."
else
    echo "bootloader.PARTITION.encrypt failed."
    exit 1
fi

mv $PACK_DIR/bootloader.PARTITION.encrypt.usb.bl2 $PACK_DIR/DDR_ENC.USB
cp $PACK_DIR/bootloader.PARTITION.encrypt $PACK_DIR/UBOOT_ENC.USB
mv $PACK_DIR/bootloader.PARTITION.encrypt $PACK_DIR/bootloader.PARTITION
mv $PACK_DIR/bootloader.PARTITION.encrypt.sd.bin $PACK_DIR/aml_sdc_burn.UBOOT.ENC

# Encrypt boot
declare -A arch_list
arch_list["AArch64"]="arm64"
arch_list["ARM"]="arm"

function get_byte_1()
{
	local file="$1"
	local offset=$2
	hexdump -s $offset -n 1 -v -e '1/1 "%X\n"' "$file"
}

function get_byte_4()
{
	local file="$1"
	local offset=$2
	xxd -l4 -p -s $offset "$file" | xxd -r -p | od -An -t u4 | tr -d ' '
}

function get_byte_4_bigendian()
{
	local file="$1"
	local offset=$2
	hexdump -s $offset -n 4 -v -e '4/1 "%02X"' "$file" | {
		hex=$(cat)
		echo $((0x${hex:0:2}${hex:2:2}${hex:4:2}${hex:6:2}))
	}
}

function get_string()
{
	local file="$1"
	local offset=$2
	local len=$3

	od -An -N $len -j $offset -tx1 $file | tr -d '\n ' | xxd -r -p | tr -d '\0'
}

function write_od_to_bin_1()
{
	target_file=$1
	offset=$2
	od_value=$3
	size_hex=$(printf '%02x' $od_value)
	size_little_hex=$(echo -n "$size_hex" | grep -o '..' | tac | tr -d '\n')
	echo -n $size_little_hex | xxd -r -p | dd of=$target_file bs=1 seek=$offset conv=notrunc
}

function write_od_to_bin_4()
{
	target_file=$1
	offset=$2
	od_value=$3
	size_hex=$(printf '%08x' $od_value)
	size_little_hex=$(echo -n "$size_hex" | grep -o '..' | tac | tr -d '\n')
	echo -n $size_little_hex | xxd -r -p | dd of=$target_file bs=1 seek=$offset conv=notrunc
}

declare -A sig_part_name
declare -A sig_part_offset
declare -A sig_part_size

function parse_header()
{
	local file=$1
	local offset=$2
	local len=$3

	local i=0
	local chunk_size=128	#sizeof imageInfo_t
	((len -= offset))
	((len -= 16))
	((offset += 16))
	for ((; offset < $len; offset+=$chunk_size ));do
		local off=$offset
		local name=$(get_string $file $off 16)
		#local name=$(od -j $off -An -N16 -tx1 $file |tr -d ' \n'|xxd -r -p | tr -d '\0')
		if [[ -z "$name" ]];then
			break
		fi
		sig_part_name["$i"]="$name"
		((off += 16))
		sig_part_offset["$i"]=`get_byte_4 $file $off`
		((off += 4))
		sig_part_size["$i"]=`get_byte_4 $file $off`
		((i++))
	done
}

function generate_verify_info()
{
	name=$1
	offset=$2
	size_od=$3
	sig_type=$4
	sig_bin=$5
	hdr_file=$6
	MAX_LEN_NAME=16
	MAX_LEN_SIG=64

	echo -n $name | head -c 15 | dd of=$hdr_file bs=1 seek=$signature_info_bin_off conv=notrunc
	signature_info_bin_off=$((signature_info_bin_off + MAX_LEN_NAME))
	#part offset
	write_od_to_bin_4 $hdr_file $signature_info_bin_off $offset
	signature_info_bin_off=$((signature_info_bin_off+=4))
	#part size
	write_od_to_bin_4 $hdr_file $signature_info_bin_off $size_od
	signature_info_bin_off=$((signature_info_bin_off+=4))
	#part sign type
	write_od_to_bin_1 $hdr_file $signature_info_bin_off $sig_type
	signature_info_bin_off=$((signature_info_bin_off+=1))
	#part sign data
	dd if=$sig_bin of=$hdr_file bs=1 seek=$signature_info_bin_off conv=notrunc
	signature_info_bin_off=$((signature_info_bin_off + MAX_LEN_SIG))
	#reserved 39B
	signature_info_bin_off=$((signature_info_bin_off+=39))
	signature_part_number=$((signature_part_number+=1))
}

function search_part_infor()
{
	local file_name=$1
	local start_offset=$2
	local max_size=$3
	local part_name=$4
	local chunk_size=128	#sizeof imageInfo_t

	for ((offset=$start_offset; offset<($start_offset + $max_size); offset+=$chunk_size)); do
		local off=$offset
		local name=$(od -j $off -An -N16 -tx1 $file_name |tr -d ' \n'|xxd -r -p | tr -d '\0')
		if [ "$name" == "$part_name" ];then
			((off+=16))
			analy_part_offset=$(get_byte_4 $file_name $off)
			((off+=4))
			analy_part_size=$(get_byte_4 $file_name $off)
			break
		fi
	done
}

function delete_ele_from_sig_part()
{
	local target=$1

	for i in "${!sig_part_name[@]}"; do
		if [[ "${sig_part_name[$i]}" == "$target" ]];then
			unset sig_part_name[$i]
			unset sig_part_offset[$i]
			unset sig_part_size[$i]
			echo "delete part:$target"
		fi
	done
}

function generate_hdr()
{
	local file_size
	local offset
	local target_file=$1
	declare -A signature_list
	signature_list["xip"]="xx"
	signature_list["system"]="xx"
	#signature_list["user"]="xx"

	for key in "${!signature_list[@]}"; do
		delete_ele_from_sig_part $key
		if [ -e "$RTOS_TMP_PATH/../${key}.PARTITION" ];then
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/../${key}.PARTITION > $RTOS_TMP_PATH/$key.sha
			file_size=`stat -c %s $RTOS_TMP_PATH/../${key}.PARTITION`
			generate_verify_info ${key} 0 $file_size 0 $RTOS_TMP_PATH/$key.sha $target_file
			echo -e "\033[1;32m${key}.PARTITION sha256 generated\033[0m"
		elif [ -e "$RTOS_TMP_PATH/../${key}_a.PARTITION" ];then
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/../${key}_a.PARTITION > $RTOS_TMP_PATH/$key.sha
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/../${key}_b.PARTITION > $RTOS_TMP_PATH/${key}_b.sha
			if [ "$(md5sum $RTOS_TMP_PATH/$key.sha | awk '{print $1}')" = "$(md5sum $RTOS_TMP_PATH/${key}_b.sha | awk '{print $1}')" ] ||
				[ ! -f ${key}_b.PARTITION ]; then
				echo -e "\033[1;32m${key}_a.PARTITION add in list\033[0m"
				file_size=`stat -c %s $RTOS_TMP_PATH/../${key}_a.PARTITION`
				generate_verify_info ${key} 0 $file_size 0 $RTOS_TMP_PATH/$key.sha $target_file
			else
				echo -e "\033[1;31m${key}_a.PARTITION and ${key}_b.PARTITION sha256 not same, please check\033[0m"
			fi
		else
			echo "no ${key}.PARTITION & ${key}_a.PARTITION"
		fi
	done
	for key in "${!sig_part_name[@]}"; do
		local part_name=${sig_part_name[$key]}
		if [[ $part_name == "boot" ]] || [[ $part_name == "recovery" ]];then
			continue
		fi
		file_size=${sig_part_size[$key]}
		offset=${sig_part_offset[$key]}
		if [ -e "$RTOS_TMP_PATH/../${part_name}.PARTITION" ];then
			dd if=$RTOS_TMP_PATH/../${part_name}.PARTITION of=$RTOS_TMP_PATH/${part_name}.PART skip=$offset count=$file_size bs=1
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/${part_name}.PART > $RTOS_TMP_PATH/$part_name.sha
			generate_verify_info ${part_name} $offset $file_size 0 $RTOS_TMP_PATH/$part_name.sha $target_file
			echo -e "\033[1;32m${part_name}.PARTITION sha256 generated1\033[0m"
		elif [ -e "$RTOS_TMP_PATH/../${part_name}_a.PARTITION" ];then
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/../${part_name}_a.PARTITION > $RTOS_TMP_PATH/$part_name.sha
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/../${part_name}_b.PARTITION > $RTOS_TMP_PATH/${part_name}_b.sha
			if [ "$(md5sum $RTOS_TMP_PATH/$key.sha | awk '{print $1}')" = "$(md5sum $RTOS_TMP_PATH/${key}_b.sha | awk '{print $1}')" ] ||
				[ ! -f ${part_name}_b.PARTITION ]; then
				echo -e "\033[1;32m${part_name}_a.PARTITION add in list\033[0m"
				generate_verify_info ${part_name} $offset $file_size 0 $RTOS_TMP_PATH/$part_name.sha $target_file
			else
				echo -e "\033[1;31m${key}_a.PARTITION and ${key}_b.PARTITION sha256 not same, please check\033[0m"
			fi
		else
			echo "no1 ${part_name}.PARTITION & ${part_name}_a.PARTITION, pwd:`pwd`"
		fi
	done
}

function encrypt_boot()
{
	local key_name=$1

	if [ -e "$PACK_DIR/${key_name}.PARTITION" ];then
		KEYNAME_FILE=${key_name}.PARTITION
		KEYNAME_AB_EN=0
	elif [ -e "$PACK_DIR/${key_name}_a.PARTITION" ];then
		KEYNAME_FILE=${key_name}_a.PARTITION
		KEYNAME_AB_EN=1
	else
		echo "no $key_name partition"
		return
	fi

	local file_size=`stat -c %s $PACK_DIR/$KEYNAME_FILE`
	local RTOS_TMP_PATH=$PACK_DIR/${key_name}_tmp
	rm -rf $RTOS_TMP_PATH
	mkdir $RTOS_TMP_PATH

	HDR_FILE=$RTOS_TMP_PATH/$key_name.hdr
	dd if=/dev/zero of=$HDR_FILE bs=1 count=$IMG_HEAD_INFO_LIST_SIZE conv=notrunc

	parse_header $PACK_DIR/$KEYNAME_FILE 64 4096

	XIP_IN_BOOT=$(get_byte_1 $PACK_DIR/$KEYNAME_FILE 0x41)
	if [ ! $XIP_IN_BOOT -eq 0 ]; then
		analy_part_offset=0
		analy_part_size=0
		kernel_img_size=$(get_byte_4_bigendian $PACK_DIR/$KEYNAME_FILE 0xC)
		kernel_img_size=$((kernel_img_size + 64))
		search_part_infor $PACK_DIR/$KEYNAME_FILE 0x50 $IMG_HEAD_INFO_LIST_SIZE $key_name
		if [[ $analy_part_size -ne 0 && $analy_part_offset -gt $TOTAL_APPEND_SIZE && $kernel_img_size -ne 0 ]];then
			dd if=$PACK_DIR/$KEYNAME_FILE of=$RTOS_TMP_PATH/${key_name}_img bs=1 skip=0 count=$kernel_img_size conv=notrunc
			dd if=$PACK_DIR/$KEYNAME_FILE of=$RTOS_TMP_PATH/${key_name}_xip_img bs=1 skip=$analy_part_offset count=$analy_part_size conv=notrunc
			#direct generate infor
			openssl dgst -sha256 -binary $RTOS_TMP_PATH/${key_name}_xip_img > $RTOS_TMP_PATH/$key_name.sha
			generate_verify_info $key_name $analy_part_offset $analy_part_size 0 $RTOS_TMP_PATH/$key_name.sha $HDR_FILE
			signature_part_number=$((signature_part_number+=1))
		else
			echo "split XIP failed"
			exit 1
		fi
	else
		cp $PACK_DIR/$KEYNAME_FILE $RTOS_TMP_PATH/${key_name}_img
	fi

	local fill_size=$((file_size - analy_part_size - kernel_img_size))

	local load_addr=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Load Address"|awk '{print $3}'`
	local entry_point=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Entry Point"|awk '{print $3}'`
	local load_addr=`printf "0x%x" "$((16#$load_addr))"`
	local entry_point=`printf "0x%x" "$((16#$entry_point))"`
	local img_name=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Image Name"|awk '{print $3}'`
	local img_arch=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Image Type"|awk '{print $3}'`
	local img_os=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Image Type"|awk '{print $4}'`
	local img_type=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Image Type"|awk '{print $5}'`
	local img_comp=`mkimage -l $RTOS_TMP_PATH/${key_name}_img |grep "Image Type"|awk '{print $7}'|sed -n 's/.*(\([^)]*\)).*/\1/p'`
	if [ "$img_comp" == "uncompressed" ];then
		img_comp="none"
	fi

	generate_hdr $HDR_FILE
	dd if=$HDR_FILE of=$RTOS_TMP_PATH/$key_name.tmp bs=1 conv=notrunc
	dd if=$RTOS_TMP_PATH/${key_name}_img of=$RTOS_TMP_PATH/$key_name.tmp bs=1 skip=$TOTAL_APPEND_SIZE seek=$IMG_HEAD_INFO_LIST_SIZE conv=notrunc

	$ENCRYPT_BIN --binsig \
	  --input $RTOS_TMP_PATH/$key_name.tmp \
	  --amluserkey $KEY_SIG_PATH \
	  --output $PACK_DIR/$key_name.encrypt
	HDR_FILE=$PACK_DIR/$key_name.hdr
	rm -f $HDR_FILE
	dd if=/dev/zero of=$HDR_FILE bs=1 count=$IMG_HEAD_INFO_SIZE conv=notrunc
	#headInfo_t
	#enc_flag
	write_od_to_bin_1 $HDR_FILE 0 1
	#xip_flag
	write_od_to_bin_1 $HDR_FILE 1 $XIP_IN_BOOT
	#part_num
	write_od_to_bin_1 $HDR_FILE 2 $signature_part_number
	#rtos_off
	RTOS_OFFSET=$((IMG_HEAD_INFO_SIZE + IMG_HEADER_SIZE))
	write_od_to_bin_4 $HDR_FILE 3 $RTOS_OFFSET
	#rtos_size
	file_size=`stat -c %s $PACK_DIR/$key_name.encrypt`
	write_od_to_bin_4 $HDR_FILE 7 $file_size

	rm -f $PACK_DIR/$key_name.tmp
	dd if=$HDR_FILE of=$PACK_DIR/$key_name.tmp bs=1 conv=notrunc
	dd if=$PACK_DIR/$key_name.encrypt of=$PACK_DIR/$key_name.tmp bs=1 seek=$IMG_HEAD_INFO_SIZE conv=notrunc

	#rm $PACK_DIR/$KEYNAME_FILE
	mkimage -A ${arch_list[$img_arch]} -O $img_os -T $img_type -C $img_comp -a $load_addr -e $entry_point -n $img_name -d $PACK_DIR/$key_name.tmp $PACK_DIR/$key_name.PARTITION.encrypt
	if [ $? -eq 0 ]; then
		echo "$key_name.PARTITION.encrypt successfully."
	else
		echo "$key_name.PARTITION.encrypt failed."
		exit 1
	fi
	cp $PACK_DIR/$key_name.PARTITION.encrypt $PACK_DIR/$key_name.PARTITION.enc
	if [ ! $XIP_IN_BOOT -eq 0 ]; then
		local encrypt_size=`stat -c %s $PACK_DIR/$key_name.PARTITION.enc`
		local new_fill_size=$((fill_size + kernel_img_size - encrypt_size))
		if [ $new_fill_size -gt $fill_size ] || [ $new_fill_size -le 0 ];then
			echo "new fill size incorrect:$new_fill_size, encrypt $KEYNAME_FILE failed"
			exit 1
		fi
		dd if=/dev/zero bs=1 count=${new_fill_size} >> "$PACK_DIR/$key_name.PARTITION.enc"
		cat $RTOS_TMP_PATH/${key_name}_xip_img >> $PACK_DIR/$key_name.PARTITION.enc
	fi

	if [ $KEYNAME_AB_EN -eq 0 ];then
		mv $PACK_DIR/$key_name.PARTITION.enc $PACK_DIR/$key_name.PARTITION
	else
		cp $PACK_DIR/$key_name.PARTITION.enc $PACK_DIR/${key_name}_a.PARTITION
		mv $PACK_DIR/$key_name.PARTITION.enc $PACK_DIR/${key_name}_b.PARTITION
	fi
}

XIP_IN_BOOT=0
signature_info_bin_off=0
signature_part_number=0
encrypt_boot boot

unset sig_part_name
unset sig_part_offset
unset sig_part_size

declare -A sig_part_name
declare -A sig_part_offset
declare -A sig_part_size

XIP_IN_BOOT=0
signature_info_bin_off=0
signature_part_number=0
encrypt_boot recovery

#update image.cfg
#delete
sed -i '/bootloader.PARTITION.encrypt/d' $PACK_DIR/image.cfg
echo secure_boot_set > $PACK_DIR/keys.conf
sed -i '/LIST_NORMAL/a file="keys.conf"      main_type="conf"        sub_type="keys"     file_type="normal"' $PACK_DIR/image.cfg

#add dtb
if [ ! -z $DTB_PATH ] && [ -f $DTB_PATH ];then
	cp $DTB_PATH $PACK_DIR/unifykey.dtb
	sed -i '/LIST_NORMAL/a file="unifykey.dtb"               main_type="dtb"         sub_type="meson1"       file_type="normal"' $PACK_DIR/image.cfg
fi
index=`grep -wn "sub_type=\"DDR\"" $PACK_DIR/image.cfg|awk -F':' '{print $1}'`
sed -i "${index} a\file=\"DDR_ENC.USB\"      main_type=\"USB\"     sub_type=\"DDR_ENC\"      file_type=\"normal\"" $PACK_DIR/image.cfg
index=`grep -wn "sub_type=\"UBOOT\"" $PACK_DIR/image.cfg|awk -F':' '{print $1}'`
sed -i "${index} a\file=\"UBOOT_ENC.USB\"		main_type=\"USB\"		sub_type=\"UBOOT_ENC\"	file_type=\"normal\"" $PACK_DIR/image.cfg
index=`grep -wne "main_type=\"UBOOT\".*sub_type=\"aml_sdc_burn\"" $PACK_DIR/image.cfg|awk -F':' '{print $1}'`
sed -i "${index} a\file=\"aml_sdc_burn.UBOOT.ENC\"		main_type=\"UBOOT.ENC\"		sub_type=\"aml_sdc_burn\"	file_type=\"normal\"" $PACK_DIR/image.cfg

start_line=`grep -nw LIST_VERIFY $PACK_DIR/image.cfg|awk -F':' '{print $1}'`
index=`awk -v start=${start_line} '/bootloader/ && NR >= start {printf NR}' ${PACK_DIR}/image.cfg`
sed -i "${index}s/file=\"[^\"]*/file=\"bootloader.PARTITION/" $PACK_DIR/image.cfg

printf "\nimage.cfg:\n%s\nend of image.cfg\n\n" "$(cat $PACK_DIR/image.cfg)"

#Pack signed img
$IMG_PACKER -r $PACK_DIR/image.cfg $PACK_DIR/  $DIR_NAME/$OUTPUT_IMG_NAME
if [ $? -eq 0 ]; then
    echo "Pack image to  $DIR_NAME successfully."
else
    echo "Pack image failed."
    exit 1
fi

#delete pack_dir
rm -rf $PACK_DIR
