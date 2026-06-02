#!/bin/bash
#
# Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
#
# SPDX-License-Identifier: MIT
#

DIST_DIR=./output/${ARCH}-${BOARD}-${PRODUCT}/images
KERNEL_BIN=${kernel_BUILD_DIR}/${KERNEL}.bin
KERNEL_BIN_B=${DIST_DIR}/freertos_b.bin

get_kernel_bin()
{
    echo "./output/${ARCH}-${BOARD}-${PRODUCT}/freertos/${KERNEL}.bin"
}

LD_TMP=${DIST_DIR}/lscript.tmp

cleanup_handler() {
    if [ -f "${LD_TMP}" ]; then
        cp "${LD_TMP}" "${BOARD_DIR}/lscript.ld"
        rm -f "${LD_TMP}"
    fi
}

########################################
# Build Bank B firmware with caching mechanism to avoid redundant builds
########################################
build_bank_b_if_needed() {
    # If Bank B firmware has already been built, reuse it directly
    #if [ -f "${KERNEL_BIN_B}" ]; then
    #    echo ">>> Reusing existing Bank B firmware: ${KERNEL_BIN_B}"
    #    return 0
    #fi

    echo ">>> Building Bank B firmware..."
    BOARD_DIR=./boards/${ARCH}/${BOARD}

    cp "${BOARD_DIR}/lscript.ld" "${LD_TMP}"

    # Modify linker script to switch flash start origin to Bank B
    sed -i \
        '/ORIGIN = configFLASH_START,/s/configFLASH_START/configFLASH_START_B/' \
        "${BOARD_DIR}/lscript.ld"

    # Execute build to generate Bank B binary
    make

    LOCAL_KERNEL_BIN="./output/${ARCH}-${BOARD}-${PRODUCT}/freertos/${KERNEL}.bin"

    if [ ! -f "${LOCAL_KERNEL_BIN}" ]; then
        echo "ERROR: Failed to build Bank B kernel: ${LOCAL_KERNEL_BIN}"
        cleanup_handler
        exit 1
    fi

    # Save Bank B binary to cache path
    cp "${LOCAL_KERNEL_BIN}" "${KERNEL_BIN_B}"

    # Restore linker script and rebuild environment back to Bank A
    cp "${LD_TMP}" "${BOARD_DIR}/lscript.ld"
    make

    rm -f "${LD_TMP}"
}

########################################
# Generate USB upgrade image
########################################
gen_usb_img() {
    trap 'cleanup_handler $LINENO' ERR
    trap 'cleanup_handler $LINENO' INT

    BOARD_DIR=./boards/${ARCH}/${BOARD}
    DIST_IMG=${DIST_DIR}/usb_upgrade.img

    # Ensure Bank B firmware is ready (reuse if cached)
    build_bank_b_if_needed

    KERNEL_BIN=$(get_kernel_bin)

    # Generate image header
    mkimage -A riscv -O openrtos -T kernel -C none \
        -a 0x10000 \
        -e 0xf0010000 \
        -n "monitor" \
        -d "${KERNEL_BIN}" \
        "${DIST_IMG}"

    # Calculate CRC32 of Bank B binary and write to designated header offset
    crc32 "${KERNEL_BIN_B}" |
        awk '{print $1}' |
        xxd -r -p > "${DIST_DIR}/crc.tmp"

    dd if="${DIST_DIR}/crc.tmp" \
        of="${DIST_IMG}" \
        bs=1 \
        seek=48 \
        conv=notrunc

    # Append Bank B binary to the end of USB upgrade image
    cat "${KERNEL_BIN_B}" >> "${DIST_IMG}"
    rm -f "${DIST_DIR}"/*.tmp

    echo "Pack USB image successfully: ${DIST_IMG}"
}

########################################
# Generate HDMI upgrade image
########################################
gen_hdmi_upgrade_img() {
    trap 'cleanup_handler $LINENO' ERR
    trap 'cleanup_handler $LINENO' INT

    BOARD_DIR=./boards/${ARCH}/${BOARD}
    DIST_IMG=${DIST_DIR}/partition_upgrade.bin

    # Ensure Bank B firmware is ready (reuse if cached)
    build_bank_b_if_needed

    KERNEL_ELF="./output/${ARCH}-${BOARD}-${PRODUCT}/freertos/${KERNEL}.elf"

    echo "KERNEL_BIN=${KERNEL_BIN_B}"
    echo "KERNEL_ELF=${KERNEL_ELF}"

    if [ ! -f "${KERNEL_BIN_B}" ]; then
        echo "ERROR: Bank B kernel bin not found: ${KERNEL_BIN_B}"
        exit 1
    fi

    # Copy cached Bank B binary directly as partition_upgrade.bin
    cp "${KERNEL_BIN_B}" "${DIST_IMG}"

    echo "Generate HDMI image successfully: ${DIST_IMG}"
}

########################################
# Generate full flash image
########################################
gen_all_flash_bin() {
    UPG_SERVER_BIN=$PWD/soc/$ARCH/$SOC/prebuilt/upgrade_server.bin

    cp "$UPG_SERVER_BIN" "$DIST_DIR"

    echo "Install $DIST_DIR/upgrade_server.bin successfully"

    BIN1=$PWD/soc/$ARCH/$SOC/prebuilt/mcuboot.bin
    DIST_IMG=$DIST_DIR/aml-monitor-flash.bin

    SIZE=65536

    dd if=/dev/zero \
        bs=$SIZE \
        count=1 \
        2>/dev/null |
        tr '\000' '\377' > "$DIST_IMG"

    dd if="$BIN1" \
        of="$DIST_IMG" \
        bs=1 \
        conv=notrunc \
        2>/dev/null

    cat "$KERNEL_BIN" >> "$DIST_IMG"

    echo "Pack image successfully:$DIST_IMG"
}

########################################
# Entry point execution
########################################
if [[ "${BASH_SOURCE[0]}" == "${0}" ]]; then
    if [ "$1" = "usb" ]; then
        gen_usb_img

    elif [ "$1" = "hdmi" ]; then
        gen_hdmi_upgrade_img

    else
        gen_all_flash_bin
    fi
fi