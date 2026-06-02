#!/bin/bash

set -eu
set -o pipefail

# Uncomment following line for debugging
# set -x

if [ -f "common.bashrc" ]; then
    source common.bashrc
fi

check_bootloader_builddir

#
# Variables and settings
#

#Offsets

OFFSET_DV_LVL1_CERT=$(( 0x5c00 ))

OFFSET_EXTPARAMS=$(( 0x6300 ))
OFFSET_EXTPARAMS_FEAT_FLAGS=$(( ${OFFSET_EXTPARAMS} + 0x10 ))
OFFSET_EXTPARAMS_SZ_SCS_TOTAL_AREA=$(( ${OFFSET_EXTPARAMS} + 0x40 ))

OFFSET_DV_LVL2_CERT=$(( ${OFFSET_EXTPARAMS} + 0x80 ))

OFFSET_BLOB_BL2_DV_SIGDATA=$(( 0x3d3b0 ))

OFFSET_BLOB_BL2E=$(( 266 * 1024 ))

## Defaults


#
# Functions
#

hack_fill_size_a_duid() {
  ## Offset is not updated yet, shall not be used
  /bin/false
  echo "44424c4b 5f504159 4c4f4144 5f454e44 \
        389ef7f2 62554596 f252f041 d100944a \
        00000000 ffffffff 00000000 ffffffff" \
    | xxd -ps -r \
    | dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none\
        seek=$(( 0x51810 )) \
        of=$1
}

function clear_feat_flags() {
  fname=$1
  dd iflag=count_bytes oflag=seek_bytes \
     conv=notrunc status=none \
     count=16 \
     seek=${OFFSET_EXTPARAMS_FEAT_FLAGS} \
     if="/dev/zero" \
     of="${fname}" \
  ; echo -n
}

function set_feat_flag() {
  fname=$1
  bit_pos=$2

  byte_pos=$(( ${bit_pos} / 8 ))
  bit_val=$(( 1 << $(( ${bit_pos} - ${byte_pos} * 8 )) ))
  bit_mask=$(( 0xFF ^ ${bit_val} ))

  ## Retrieve
  val="0x$(dd iflag=skip_bytes,count_bytes status=none \
              skip=$(( ${OFFSET_EXTPARAMS_FEAT_FLAGS} + ${byte_pos} )) count=1 \
              if=${fname} \
           | xxd -ps)" \
  ; echo -n
  ## Update
  val=$(( $val | ${bit_val} ))
  ## Write-back
  printf '%02x' $val | xxd -ps -r \
    | dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none \
         count=1 seek=$(( ${OFFSET_EXTPARAMS_FEAT_FLAGS} + ${byte_pos} )) \
         of=$1 \
  ; echo -n
}

#
# Main
#

# Input files
FIN_BB1ST_BIN="intermediate/bb1st.bin"
FIN_BLOB_BL2E="intermediate/blob-bl2e.bin"

# Output filename according to size of BL2E
FOUT_REFIMG_PREFIX="output/stbmRef"
FOUT_REFIMG_SUFFIX="Img.bin"

SZ_BLOB_BL2E=$(stat -c %s -L ${FIN_BLOB_BL2E})

case "${SZ_BLOB_BL2E}" in
  112272)
    FOUT_REFIMG_SZNAME="A"
    _sz_scs_total_area="b0f00500"
    ;;
  145040)
    FOUT_REFIMG_SZNAME="B"
    _sz_scs_total_area="b0700600"
    ;;
  276112)
    FOUT_REFIMG_SZNAME="C"
    _sz_scs_total_area="b0700800"
    ;;
  1062544)
    FOUT_REFIMG_SZNAME="D"
    _sz_scs_total_area="b0701400"
    ;;
  *)
    echo "ERROR: unsupported size of 'blob-bl2e.bin': ${SZ_BLOB_BL2E}"
    exit -1
    ;;
esac

val_scs_total_area=$(
    echo ${_sz_scs_total_area} \
        | xxd -ps -r \
        | xxd -g4 -e | xxd -r -g4 \
        | xxd -ps \
)
val_scs_total_area=$(( 0x${val_scs_total_area} ))

FOUT_REFIMG_NAME="${FOUT_REFIMG_PREFIX}${FOUT_REFIMG_SUFFIX}"

# Generate 'refSize?Img.bin'

## BB1ST
cat ${FIN_BB1ST_BIN} > ${FOUT_REFIMG_NAME}
truncate -s ${OFFSET_BLOB_BL2E} ${FOUT_REFIMG_NAME}

## BLOB BL2E
cat ${FIN_BLOB_BL2E} >> ${FOUT_REFIMG_NAME}
truncate -s ${val_scs_total_area} ${FOUT_REFIMG_NAME}

# Set flags
clear_feat_flags ${FOUT_REFIMG_NAME}

## FLAG_DISABLE_NAND_PAGE_0_EXT_PARAMS
set_feat_flag ${FOUT_REFIMG_NAME} 0

if [ "x${CONFIG_FLASHPROT_ENABLE}" == "xy" ]; then
  ## FLAG_BL2E_FLASHPROT_ENABLE
  set_feat_flag ${FOUT_REFIMG_NAME} 127
fi

#
# Currently FIP script generates 'bb1st.bin', 'blob-bl2e.bin' and 'blob-bl2x'
# through different round of run. In case that 'bb1st.bin' is taken from
# prebuilt image where as 'blob-bl2e.bin' is built from source code with
# different size of payload, 'Size of SCS total Area' in 'bb1st.bin' cannot be
# updated since it's used as is
#
# Solution: always update size of total area in ExtStartParams according to
# size of 'blob-bl2e'

echo ${_sz_scs_total_area} | xxd -ps -r \
  | dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none \
       count=4 seek=$(( ${OFFSET_EXTPARAMS_SZ_SCS_TOTAL_AREA} )) \
       of=${FOUT_REFIMG_NAME} \
; echo -n

# Fill nonces of Device Level-1/2 PubRSA with 0
dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none\
  count=16 seek=$(( ${OFFSET_DV_LVL1_CERT} + 0x10 )) \
  if=/dev/zero of=${FOUT_REFIMG_NAME} \
; echo -n

dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none\
  count=16 seek=$(( ${OFFSET_DV_LVL2_CERT} + 0x10 )) \
  if=/dev/zero of=${FOUT_REFIMG_NAME} \
; echo -n

### !!! HACK !!! ###

# TestHarness Baseline always copies DUIDs from location of SizeA image
#hack_fill_size_a_duid ${FOUT_REFIMG_NAME}

# Generate 'sha256partial-bl2.bin'
FOUT_BL2_PARTIAL="output/sha256partial-bl2.bin"

cat ${FIN_BB1ST_BIN} \
  | dd iflag=skip_bytes,count_bytes skip=$(( ${OFFSET_BLOB_BL2_DV_SIGDATA} + 0x10 )) count=128 status=none \
  > ${FOUT_BL2_PARTIAL}

# Clear SHA256 intermediate data

##  BLOB BL2
dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none \
   seek=$(( ${OFFSET_BLOB_BL2_DV_SIGDATA} + 0x10 )) count=128 \
   if=/dev/zero \
   of=${FOUT_REFIMG_NAME} \
; echo -n

## BLOB BL2E
dd iflag=count_bytes oflag=seek_bytes conv=notrunc status=none \
   seek=$(( ${val_scs_total_area} - (512 + 4640) - 32 )) count=128 \
   if=/dev/zero \
   of=${FOUT_REFIMG_NAME} \
; echo -n

# vim: set tabstop=2 expandtab shiftwidth=2:
