# Common machine configuration for NI IBA boards built on Gen1 Versal silicon
# (SOC_FAMILY "versal": Cortex-A72 APU, PMC/PPU + PSM MicroBlaze, PDI boot).
#
# Including machine confs are expected to define, before requiring this file:
#   BBMULTICONFIG / TUNEFILE / PLM_* / PSM_*  - the MicroBlaze domain builds
#   SDT_URI / SDT_URI[S] / PDI_PATH           - the hardware handoff artifacts
#   LIBXIL_CONFIG and the *-features.conf     - the lopper-derived ESW config
#
# Gen2 Versal (SOC_FAMILY "versal-2ve-2vm") is NOT compatible with this file:
# it uses Cortex-A78AE and replaces the PSM with an ASU.

# Family-level override, ranked below the machine's own override.
MACHINEOVERRIDES =. "iba:"

# Set the default (linux) domain device tree
CONFIG_DTFILE_DIR := "${@bb.utils.which(d.getVar('BBPATH'), 'conf/dts/${MACHINE}')}"
CONFIG_DTFILE ?= "${CONFIG_DTFILE_DIR}/cortexa72-linux.dts"
CONFIG_DTFILE[vardepsexclude] += "CONFIG_DTFILE_DIR"
# Limit the inclusion of the system-user.dtsi overlay to only the cortexa72-linux.dts device tree since it contains
# settings that are only valid for the Linux domain and would cause build issues if applied to the microblaze-pmc or
# microblaze-psm device trees.
EXTRA_DT_INCLUDE_FILES += "${@'%s/system-user.dtsi' % d.getVar('CONFIG_DTFILE_DIR') if (d.getVar('CONFIG_DTFILE') or '').endswith('cortexa72-linux.dts') else ''}"

# Yocto arm-trusted-firmware(TF-A) variables
TFA_CONSOLE ?= "pl011"
TFA_BL33_LOAD ?= "0x8000000"

# Set DDR Base address for u-boot-xlnx-scr variables
DDR_BASEADDR ?= "0x0"
SKIP_APPEND_BASEADDR ?= "0"

# Yocto KERNEL Variables
UBOOT_ENTRYPOINT  ?= "0x200000"
UBOOT_LOADADDRESS ?= "0x200000"

# Required generic machine inclusion
require conf/machine/versal-generic.conf

# This is an 'SDT' based BSP
XILINX_WITH_ESW = "sdt"

# Set the system device trees
SYSTEM_DTFILE_DEPENDS = "sdt-artifacts"
SYSTEM_DTFILE_DIR = "${RECIPE_SYSROOT}${datadir}/sdt/${MACHINE}"
SYSTEM_DTFILE = "${SYSTEM_DTFILE_DIR}/system-top.dts"

# Versal PDI
PDI_PATH_DEPENDS = "sdt-artifacts"
PDI_PATH_DIR = "${RECIPE_SYSROOT}${datadir}/sdt/${MACHINE}"

# Update bootbin to use proper device tree
BIF_PARTITION_IMAGE[device-tree] = "${RECIPE_SYSROOT}/boot/devicetree/${@os.path.basename(d.getVar('CONFIG_DTFILE').replace('.dts', '.dtb'))}"

# Enable FIT image generation
KERNEL_CLASSES += "kernel-fitimage"
KERNEL_IMAGETYPES += "fitImage"
FIT_IMAGE = "fitImage"

# Ensure the DTB is included inside the FIT image
EXTERNAL_KERNEL_DEVICETREE = "${DEPLOY_DIR_IMAGE}/devicetree"
FIT_CONF_FDT = "cortexa72-linux.dtb"
# This is the name of the DTB image section inside the fitImage file. This variable is used by
# u-boot-xlnx-scr.bbappend to generate the u-boot boot.scr boot script.
FIT_DTB_IMAGE_NAME = "fdt-${FIT_CONF_FDT}"

# Use a non-default disk partition layout.
WKS_FILES = "iba.wks"

# Generate WIC images for both QEMU and real hardware
IMAGE_FSTYPES += "wic"

# Even though we are using a wks file, tell wic not to update the fstab file but leave it
# alone. This way we get the same fstab file in our .wic[.qemu-sd] images that we get in
# our RAUC update bundles.
WIC_CREATE_EXTRA_ARGS += "--no-fstab-update"

# Since we are using a non-default disk partition layout, we must override variables that
# indicate the A/B partitions containing the fitImage and rootfs. These partition numbers
# must be consistent with the contents of the .wks file. These variables are used by
# u-boot-xlnx-scr.bb and .bbappend to generate the u-boot boot.scr boot script.
FIT_IMAGE_PARTITION_A = "2"
FIT_IMAGE_PARTITION_B = "3"
ROOTFS_PARTITION_A = "5"
ROOTFS_PARTITION_B = "6"
RAUC_SLOT_A = "rootfs.0"
RAUC_SLOT_B = "rootfs.1"
KERNEL_ROOT_SD = "root=/dev/${bootdev}${rootfs_partition} ro rootwait rauc.slot=${rauc_slot}"

# These sizes must match the kernel and rootfs partition sizes defined in the .wks file.
# Units are kbytes.
KERNEL_PARTITION_SIZE = "204800"
ROOTFS_PARTITION_SIZE = "614400"
