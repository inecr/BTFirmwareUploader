/*
 *
 * Copyright (C) 2012-2016 by EMlyDinEsHMG
 * Copyright (c) 2026 inecr
 *
 * Bluetooth Firmware Uploader v3.1 for Mac OSX
 *
 * Patches Atheros AR3011/AR3012 Bluetooth controller firmwares
 * which is needed for these devices to work with Apple Bluetooth drivers.
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published
 * by the Free Software Foundation.
 *
 * Trademarks are the property of their respective owners.
 *
 *
 * @APPLE_LICENSE_HEADER_START@
 *
 * This file contains Original Code and/or Modifications of Original Code
 * as defined in and that are subject to the Apple Public Source License
 * Version 2.0 (the 'License'). You may not use this file except in
 * compliance with the License. Please obtain a copy of the License at
 * http://www.opensource.apple.com/apsl/ and read it before using this
 * file.
 *
 * The Original Code and all software distributed under the License are
 * distributed on an 'AS IS' basis, WITHOUT WARRANTY OF ANY KIND, EITHER
 * EXPRESS OR IMPLIED, AND APPLE HEREBY DISCLAIMS ALL SUCH WARRANTIES,
 * INCLUDING WITHOUT LIMITATION, ANY WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE, QUIET ENJOYMENT OR NON-INFRINGEMENT.
 * Please see the License for the specific language governing rights and
 * limitations under the License.
 *
 * @APPLE_LICENSE_HEADER_END@
 */

#include "BTFirmwareUploader.h"

#define DEBUG_ADV 0
#if DEBUG_ADV
#define DEBUG_LOG(fmt, args...) IOLog(fmt, ## args)
#else
#define DEBUG_LOG(fmt, args...)
#endif

#define DEBUG_BASIC 1
#if DEBUG_BASIC
#define DEBUG_BASIC_LOG(fmt, args...) IOLog(fmt, ## args)
#else
#define DEBUG_BASIC_LOG(fmt, args...)
#endif

// Atheros AR3011 fw
#include "ath3k-win-fw.h"
#include "ath3k-win-fw-2.h"
#include "ath3k-win-fw-3.h"
#include "ath3k-linux-fw.h"

// Atheros AR3012 fw
#include "AthrBT_0x01020001.h"
#include "AthrBT_0x0102020x.h"
#include "AthrBT_0x11020x00.h"
#include "AthrBT_0x31010x00.h"
#include "AthrBT_0x41020000.h"

#include "ramps_0x01020001.h"
#include "ramps_0x01020200.h"
#include "ramps_0x01020201.h"
#include "ramps_0x11020000.h"
#include "ramps_0x11020100.h"
#include "ramps_0x31010000.h"
#include "ramps_0x31010100.h"
#include "ramps_0x41020000.h"

struct Ath3012PatchEntry {
    unsigned int    romVersion;
    unsigned char*  linuxBuf;
    unsigned int    linuxSize;
    unsigned char*  winBuf;
    unsigned int    winSize;
};

struct Ath3012RampsEntry {
    unsigned int    romVersion;
    unsigned char   refClock;
    unsigned char*  linuxBuf;
    unsigned int    linuxSize;
    unsigned char*  winBuf;
    unsigned int    winSize;
};

static const Ath3012PatchEntry kAR3012Patches[] = {
    { 0x11020000, ath3k_linux_11020000_dfu_buf, sizeof(ath3k_linux_11020000_dfu_buf), ath3k_win_11020000_dfu_buf, sizeof(ath3k_win_11020000_dfu_buf) },
    { 0x11020100, NULL,                         0,                                     ath3k_win_11020100_dfu_buf, sizeof(ath3k_win_11020100_dfu_buf) },
    { 0x01020001, ath3k_linux_01020001_dfu_buf, sizeof(ath3k_linux_01020001_dfu_buf), NULL,                       0 },
    { 0x01020200, ath3k_linux_01020200_dfu_buf, sizeof(ath3k_linux_01020200_dfu_buf), ath3k_win_01020200_dfu_buf, sizeof(ath3k_win_01020200_dfu_buf) },
    { 0x01020201, ath3k_linux_01020201_dfu_buf, sizeof(ath3k_linux_01020201_dfu_buf), ath3k_win_01020201_dfu_buf, sizeof(ath3k_win_01020201_dfu_buf) },
    { 0x31010000, ath3k_linux_31010000_dfu_buf, sizeof(ath3k_linux_31010000_dfu_buf), ath3k_win_31010000_dfu_buf, sizeof(ath3k_win_31010000_dfu_buf) },
    { 0x31010100, NULL,                         0,                                     ath3k_win_31010100_dfu_buf, sizeof(ath3k_win_31010100_dfu_buf) },
    { 0x41020000, ath3k_linux_41020000_dfu_buf, sizeof(ath3k_linux_41020000_dfu_buf), ath3k_win_41020000_dfu_buf, sizeof(ath3k_win_41020000_dfu_buf) },
};

static const Ath3012RampsEntry kAR3012Ramps[] = {
    { 0x11020000, ATH3K_XTAL_FREQ_40M, ath3k_linux_ramps_0x11020000_40_buf, sizeof(ath3k_linux_ramps_0x11020000_40_buf), ath3k_win_ramps_0x11020000_40_buf, sizeof(ath3k_win_ramps_0x11020000_40_buf) },
    { 0x11020100, ATH3K_XTAL_FREQ_40M, NULL,                                0,                                           ath3k_win_ramps_0x11020100_40_buf, sizeof(ath3k_win_ramps_0x11020100_40_buf) },
    { 0x01020001, ATH3K_XTAL_FREQ_26M, ath3k_linux_ramps_0x01020001_26_buf, sizeof(ath3k_linux_ramps_0x01020001_26_buf), NULL,                              0 },
    { 0x01020200, ATH3K_XTAL_FREQ_26M, ath3k_linux_ramps_0x01020200_26_buf, sizeof(ath3k_linux_ramps_0x01020200_26_buf), ath3k_win_ramps_0x01020200_26_buf, sizeof(ath3k_win_ramps_0x01020200_26_buf) },
    { 0x01020200, ATH3K_XTAL_FREQ_40M, ath3k_linux_ramps_0x01020200_40_buf, sizeof(ath3k_linux_ramps_0x01020200_40_buf), ath3k_win_ramps_0x01020200_40_buf, sizeof(ath3k_win_ramps_0x01020200_40_buf) },
    { 0x01020201, ATH3K_XTAL_FREQ_26M, ath3k_linux_ramps_0x01020201_26_buf, sizeof(ath3k_linux_ramps_0x01020201_26_buf), ath3k_win_ramps_0x01020201_26_buf, sizeof(ath3k_win_ramps_0x01020201_26_buf) },
    { 0x01020201, ATH3K_XTAL_FREQ_40M, ath3k_linux_ramps_0x01020201_40_buf, sizeof(ath3k_linux_ramps_0x01020201_40_buf), ath3k_win_ramps_0x01020201_40_buf, sizeof(ath3k_win_ramps_0x01020201_40_buf) },
    { 0x31010000, ATH3K_XTAL_FREQ_40M, ath3k_linux_ramps_0x31010000_40_buf, sizeof(ath3k_linux_ramps_0x31010000_40_buf), ath3k_win_ramps_0x31010000_40_buf, sizeof(ath3k_win_ramps_0x31010000_40_buf) },
    { 0x31010100, ATH3K_XTAL_FREQ_40M, NULL,                                0,                                           ath3k_win_ramps_0x31010100_40_buf, sizeof(ath3k_win_ramps_0x31010100_40_buf) },
    { 0x41020000, ATH3K_XTAL_FREQ_40M, ath3k_linux_ramps_0x41020000_40_buf, sizeof(ath3k_linux_ramps_0x41020000_40_buf), ath3k_win_ramps_0x41020000_40_buf, sizeof(ath3k_win_ramps_0x41020000_40_buf) },
};

static unsigned int gUploadCount = 0;
static uint64_t     gLastUploadTime = 0;
static bool         gLastUpdResetSuccess = false;

OSDefineMetaClassAndStructors(BTFirmwareUploader, IOService)
#define super IOService

bool BTFirmwareUploader::init(OSDictionary *propTable)
{
    _USBDev            = NULL;
    _USBDevIntf        = NULL;
    _USBOutPipe        = NULL;
    _mDeviceLock       = NULL;
    _wOutPipe          = 0;
    _productID         = 0;
    _vendorID          = 0;
    _useCtrlPipe       = false;
    _isAR3012Bluetooth = false;
    _useLinuxFw        = false;
    _ath3kWinFw        = 0;

    return super::init(propTable);
}

bool BTFirmwareUploader::terminate(IOOptionBits options)
{
    DEBUG_LOG("%s :: Terminate\n", getName());
    gLastUpdResetSuccess = true;
    return super::terminate(options);
}

void BTFirmwareUploader::free()
{
    if (_USBDevIntf) {
        _USBDevIntf->close(this);
        _USBDevIntf = NULL;
    }
    if (_USBDev) {
        _USBDev->close(this);
        _USBDev = NULL;
    }
    if (_mDeviceLock) {
        IOLockFree(_mDeviceLock);
        _mDeviceLock = NULL;
    }
    super::free();
}

bool BTFirmwareUploader::start(IOService *provider)
{
    clock_get_uptime(&_now);

    if (((_now - gLastUploadTime) / 1000000) < 1000 && gUploadCount > 0) {
        if (gLastUpdResetSuccess) {
            DEBUG_LOG("%s :: Firmware already updated, Ignoring.\n", getName());
            return false;
        }
        DEBUG_BASIC_LOG("%s :: Last update was very recent, creating 1 sec delay to avoid issues\n", getName());
        IOSleep(1000);
    }

    IOLog("Bluetooth Firmware Uploader v3.1.5 (Atheros AR3011/AR3012) Copyright (c) EMlyDinEsH 2012-2016, Copyright (c) 2026 inecr.\n");

    if (OSNumber* pID = OSDynamicCast(OSNumber, getProperty("idProduct")))
        _productID = pID->unsigned32BitValue();
    if (OSNumber* vID = OSDynamicCast(OSNumber, getProperty("idVendor")))
        _vendorID = vID->unsigned32BitValue();

    DEBUG_BASIC_LOG("%s :: ProductID 0x%x, VendorID 0x%x\n", getName(), _productID, _vendorID);

    if (isUnsupportedOSXVersion()) {
        IOLog("%s :: This kext only supports OS X 10.10 or lower.\n", getName());
        return false;
    }

    if (!ReadPlistConfig())
        return false;

    _mDeviceLock = IOLockAlloc();
    if (!_mDeviceLock) {
        IOLog("%s :: Failed to allocate mutex lock.\n", getName());
        return false;
    }

    _USBDev = OSDynamicCast(IOUSBDevice, provider);
    if (!_USBDev) {
        IOLog("%s :: Provider isn't a USB device.\n", getName());
        return false;
    }

    if (initializeUSBDevice() || findInterface() || findPipes())
        return false;

    if (!processAth3kFwUpdate())
        return false;

    IOSleep(100);

    DEBUG_LOG("%s :: Sending standard device reset...\n", getName());
    gLastUpdResetSuccess = false;
    IOReturn ret = _USBDev->ResetDevice();
    if (ret)
        DEBUG_LOG("%s :: Failed to reset the device, error (0x%x).\n", getName(), ret);

    USBStatus devStatus = 0;
    ret = _USBDev->GetDeviceStatus(&devStatus);
    if (ret)
        IOLog("%s :: Unable to get device status, error (0x%x)\n", getName(), ret);
    else
        IOLog("%s :: Device status %d\n", getName(), (int)devStatus);

    clock_get_uptime(&_now);
    gLastUploadTime = _now;

    return false; // allow Apple Bluetooth driver to load
}

bool BTFirmwareUploader::isUnsupportedOSXVersion()
{
    IORegistryEntry *ioregRoot = IORegistryEntry::getRegistryRoot();
    if (!ioregRoot)
        return false;

    OSString *buildObj = OSDynamicCast(OSString, ioregRoot->getProperty("IOKitBuildVersion"));
    if (!buildObj)
        return false;

    // Format: "Darwin Kernel Version XX.Y.Z: ..." -> extract 4th token major version
    const char *s = buildObj->getCStringNoCopy();
    int token = 0;
    while (*s && token < 3) {
        if (*s++ == ' ')
            token++;
    }

    unsigned int majorVer = 0;
    while (*s >= '0' && *s <= '9') {
        majorVer = majorVer * 10 + (unsigned int)(*s - '0');
        s++;
    }

    DEBUG_LOG("%s :: Darwin major version %u\n", getName(), majorVer);
    return majorVer >= 15; // 15+ is OS X 10.11+
}

bool BTFirmwareUploader::ReadPlistConfig()
{
    OSString *btCntrl = OSDynamicCast(OSString, getProperty("BTController"));
    if (!btCntrl) {
        IOLog("%s :: Bluetooth controller name missing from plist, aborting.\n", getName());
        return false;
    }

    const char *ctrlName = btCntrl->getCStringNoCopy();
    if (!strncmp(ctrlName, BTUSB_ATH3011, strlen(ctrlName)))
        _isAR3012Bluetooth = false;
    else if (!strncmp(ctrlName, BTUSB_ATH3012, strlen(ctrlName)))
        _isAR3012Bluetooth = true;
    else {
        IOLog("%s :: Unsupported BTController '%s' in plist.\n", getName(), ctrlName);
        return false;
    }

    DEBUG_BASIC_LOG("%s :: Atheros %s Bluetooth detected\n", getName(), _isAR3012Bluetooth ? "AR3012" : "AR3011");

    _useLinuxFw = (kOSBooleanTrue == getProperty("Use Linux fw"));
    if (!_useLinuxFw && !_isAR3012Bluetooth) {
        OSNumber *winFwObj = OSDynamicCast(OSNumber, getProperty("Windows fw"));
        if (!winFwObj) {
            IOLog("%s :: Windows fw value missing from plist, aborting.\n", getName());
            return false;
        }
        _ath3kWinFw = winFwObj->unsigned32BitValue();
    }

    DEBUG_BASIC_LOG("%s :: Using %s firmware\n", getName(), _useLinuxFw ? "Linux" : "Windows");

    if (OSNumber* out = OSDynamicCast(OSNumber, getProperty("Pipe OUT"))) {
        _wOutPipe = out->unsigned32BitValue();
        _useCtrlPipe = (_wOutPipe == 0);
        DEBUG_LOG("%s :: Using Pipe %d for OUT\n", getName(), _wOutPipe);
    }

    return true;
}

IOReturn BTFirmwareUploader::initializeUSBDevice()
{
    IOReturn ret = _USBDev->ResetDevice();
    if (ret) {
        IOLog("%s :: Failed to reset the device (error 0x%x)\n", getName(), ret);
        return ret;
    }

    if (_USBDev->GetNumConfigurations() < 1) {
        IOLog("%s :: No composite configurations found\n", getName());
        return kIOReturnError;
    }

    const IOUSBConfigurationDescriptor *confDesc = _USBDev->GetFullConfigurationDescriptor(0);
    if (!confDesc) {
        IOLog("%s :: No configuration descriptor found\n", getName());
        return kIOReturnError;
    }

    if (!_USBDev->open(this)) {
        IOLog("%s :: Unable to open device for configuration\n", getName());
        return kIOReturnError;
    }

    ret = _USBDev->SetConfiguration(this, confDesc->bConfigurationValue, true);
    if (ret) {
        IOLog("%s :: Unable to set the configuration\n", getName());
        return ret;
    }

    return kIOReturnSuccess;
}

IOReturn BTFirmwareUploader::findInterface()
{
    IOUSBFindInterfaceRequest intfRequest;
    intfRequest.bInterfaceClass    = kIOUSBFindInterfaceDontCare;
    intfRequest.bInterfaceSubClass = kIOUSBFindInterfaceDontCare;
    intfRequest.bInterfaceProtocol = kIOUSBFindInterfaceDontCare;
    intfRequest.bAlternateSetting  = kIOUSBFindInterfaceDontCare;

    _USBDevIntf = _USBDev->FindNextInterface(NULL, &intfRequest);
    if (!_USBDevIntf) {
        IOLog("%s :: unable to find interface\n", getName());
        return kIOReturnError;
    }

    if (!_USBDevIntf->open(this)) {
        IOLog("%s :: unable to open interface\n", getName());
        return kIOReturnError;
    }

    return kIOReturnSuccess;
}

IOReturn BTFirmwareUploader::findPipes()
{
    if (_useCtrlPipe) {
        _USBOutPipe = _USBDevIntf->GetPipeObj(_wOutPipe);
        if (_USBOutPipe)
            return kIOReturnSuccess;
        _useCtrlPipe = false;
        IOLog("%s :: Failed to find control pipe %d, trying Bulk OUT pipe\n", getName(), _wOutPipe);
    }

    if (_wOutPipe == 0) {
        IOUSBFindEndpointRequest pipereq;
        pipereq.type      = kUSBBulk;
        pipereq.direction = kUSBOut;
        _USBOutPipe = _USBDevIntf->FindNextPipe(NULL, &pipereq);
    } else {
        _USBOutPipe = _USBDevIntf->GetPipeObj(_wOutPipe);
    }

    if (!_USBOutPipe) {
        IOLog("%s :: Failed to find Bulk OUT pipe\n", getName());
        return kIOReturnError;
    }

    _wOutPipe = _USBOutPipe->GetEndpointNumber();
    return kIOReturnSuccess;
}

bool BTFirmwareUploader::uploadFirmware(const char *label, unsigned char *buf, unsigned int size)
{
    if (!buf || size <= FW_HDR_SIZE) {
        IOLog("%s :: Invalid %s buffer size (%u).\n", getName(), label, size);
        return false;
    }

    DEBUG_BASIC_LOG("%s :: Uploading %s (%u bytes)...\n", getName(), label, size);

    if (sendHCICommandRequest(0x40, ATH3K_DNLOAD, buf, FW_HDR_SIZE, USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to initiate %s transfer.\n", getName(), label);
        return false;
    }

    IOLockLock(_mDeviceLock);
    IOReturn ret = writeFirmwareToDevice(buf + FW_HDR_SIZE, size - FW_HDR_SIZE);
    IOLockUnlock(_mDeviceLock);

    if (ret) {
        IOLog("%s :: Failed to load %s into device.\n", getName(), label);
        return false;
    }

    DEBUG_BASIC_LOG("%s :: %s loaded successfully.\n", getName(), label);
    return true;
}

bool BTFirmwareUploader::processAth3kFwUpdate()
{
    unsigned char state = 0;
    if (sendHCICommandRequest(0xc0, USB_REQ_GET_STATE, &state, 1, USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to get the device state.\n", getName());
        return false;
    }
    DEBUG_LOG("%s :: Device state 0x%x\n", getName(), state);

    if (!_isAR3012Bluetooth) {
        if (state == USB_FIRMWARE_RAM_MODE) {
            DEBUG_BASIC_LOG("%s :: Firmware already available in RAM, aborting upload.\n", getName());
            return false;
        }

        unsigned char* buf = NULL;
        unsigned int size = 0;

        if (_useLinuxFw) {
            buf = ath3k_linux_fw_buf;
            size = sizeof(ath3k_linux_fw_buf);
        } else if (_ath3kWinFw == 1) {
            buf = ath3k_win_fw_buf;
            size = sizeof(ath3k_win_fw_buf);
        } else if (_ath3kWinFw == 2) {
            buf = ath3k_win_fw_2_buf;
            size = sizeof(ath3k_win_fw_2_buf);
        } else {
            buf = ath3k_win_fw_3_buf;
            size = sizeof(ath3k_win_fw_3_buf);
        }

        if (!uploadFirmware("AR3011 firmware", buf, size))
            return false;

        gUploadCount++;
        return true;
    }

    if (state & ATH3K_SYSCFG_UPDATE) {
        DEBUG_BASIC_LOG("%s :: Updated firmware already available in RAM, aborting upload.\n", getName());
        return false;
    }

    bool needPatch = !(state & ATH3K_PATCH_UPDATE);
    if (!ath3012PatchAndSysConfig(needPatch))
        return false;

    gUploadCount++;
    return true;
}

bool BTFirmwareUploader::ath3012PatchAndSysConfig(bool patchFw)
{
    struct ath3k_version fw_version;
    if (sendHCICommandRequest(0xc0, ATH3K_GETVERSION, &fw_version, sizeof(fw_version), USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to get the firmware version\n", getName());
        return false;
    }

    DEBUG_LOG("%s :: Firmware version 0x%x, Ref Clock 0x%x\n", getName(), fw_version.rom_version, fw_version.ref_clock);

    if (patchFw) {
        unsigned char *patch_buf = NULL;
        unsigned int patch_fw_size = 0;

        for (size_t i = 0; i < sizeof(kAR3012Patches) / sizeof(kAR3012Patches[0]); i++) {
            const Ath3012PatchEntry &e = kAR3012Patches[i];
            if (e.romVersion == fw_version.rom_version) {
                bool pickLinux = (_useLinuxFw && e.linuxBuf) || !e.winBuf;
                patch_buf     = pickLinux ? e.linuxBuf  : e.winBuf;
                patch_fw_size = pickLinux ? e.linuxSize : e.winSize;
                break;
            }
        }

        if (!patch_buf || patch_fw_size < 8) {
            IOLog("%s :: Unsupported AR3012 ROM version 0x%x for patch.\n", getName(), fw_version.rom_version);
            return false;
        }

        struct ath3k_version patch_fw_version;
        memcpy(&patch_fw_version.rom_version,   patch_buf + patch_fw_size - 8, sizeof(unsigned int));
        memcpy(&patch_fw_version.build_version, patch_buf + patch_fw_size - 4, sizeof(unsigned int));

        if ((patch_fw_version.rom_version != fw_version.rom_version) ||
            (patch_fw_version.build_version <= fw_version.build_version))
        {
            IOLog("%s :: Patch firmware version did not match with device firmware\n", getName());
            return false;
        }

        if (!uploadFirmware("AR3012 patch", patch_buf, patch_fw_size))
            return false;
    }

    unsigned char dev_state = 0;
    if (sendHCICommandRequest(0xc0, USB_REQ_GET_STATE, &dev_state, 1, USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to get device state after patch.\n", getName());
        return false;
    }

    unsigned char *ramps_buf = NULL;
    unsigned int ramps_buf_size = 0;

    for (size_t i = 0; i < sizeof(kAR3012Ramps) / sizeof(kAR3012Ramps[0]); i++) {
        const Ath3012RampsEntry &e = kAR3012Ramps[i];
        if (e.romVersion == fw_version.rom_version && e.refClock == fw_version.ref_clock) {
            bool pickLinux = (_useLinuxFw && e.linuxBuf) || !e.winBuf;
            ramps_buf      = pickLinux ? e.linuxBuf  : e.winBuf;
            ramps_buf_size = pickLinux ? e.linuxSize : e.winSize;
            break;
        }
    }

    if (!ramps_buf) {
        IOLog("%s :: Unsupported AR3012 ROM 0x%x / ref clock 0x%x for sysconfig.\n", getName(), fw_version.rom_version, fw_version.ref_clock);
        return false;
    }

    if (!uploadFirmware("AR3012 sysconfig", ramps_buf, ramps_buf_size))
        return false;

    if (!ath3012SetNormalMode())
        return false;

    if (sendHCICommandRequest(kUSBVendor, USB_REG_SWITCH_VID_PID, NULL, 0, 1000))
        DEBUG_LOG("%s :: Failed to switch PID and VID, but mostly it's fine.\n", getName());

    return true;
}

bool BTFirmwareUploader::ath3012SetNormalMode()
{
    unsigned char dev_State = 0;
    if (sendHCICommandRequest(0xc0, USB_REQ_GET_STATE, &dev_State, 1, USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to get the device state.\n", getName());
        return false;
    }

    if ((dev_State & ATH3K_MODE_MASK) == ATH3K_NORMAL_MODE)
        return true;

    if (sendHCICommandRequest(kUSBVendor, ATH3K_SET_NORMAL_MODE, NULL, 0, USB_CNTRL_REQ_TIMEOUT)) {
        IOLog("%s :: Failed to set device to normal mode.\n", getName());
        return false;
    }

    return true;
}

IOReturn BTFirmwareUploader::writeFirmwareToDevice(unsigned char* fwBuffer, UInt32 buffer_size)
{
    if (!fwBuffer) {
        IOLog("%s :: Firmware buffer is empty.\n", getName());
        return kIOReturnError;
    }

    IOMemoryDescriptor* writeMemDesc = IOMemoryDescriptor::withAddress(_writeBuffer, BULK_SIZE, kIODirectionOut);
    if (!writeMemDesc) {
        IOLog("%s :: Failed to map memory descriptor\n", getName());
        return kIOReturnNoMemory;
    }

    IOReturn ret = writeMemDesc->prepare();
    if (ret) {
        IOLog("%s :: Failed to prepare memory descriptor, error (0x%x)\n", getName(), ret);
        writeMemDesc->release();
        return ret;
    }

    UInt32 transferred_size = 0;
    while (buffer_size) {
        UInt32 send_size = buffer_size < BULK_SIZE ? buffer_size : BULK_SIZE;
        memcpy(_writeBuffer, fwBuffer, send_size);

        ret = _USBOutPipe->Write(writeMemDesc, 3000, 3000, send_size);
        if (ret) {
            IOLog("%s :: Failed to write firmware to bulk pipe (0x%x) after %u bytes, left %u bytes\n", getName(), ret, transferred_size, buffer_size);
            break;
        }

        fwBuffer         += send_size;
        buffer_size      -= send_size;
        transferred_size += send_size;
    }

    if (writeMemDesc->complete() != kIOReturnSuccess && ret == kIOReturnSuccess)
        ret = kIOReturnError;

    writeMemDesc->release();
    return ret;
}

IOReturn BTFirmwareUploader::sendHCICommandRequest(UInt8 reqType, UInt8 request, void* data, UInt16 length, UInt16 timeout)
{
    IOLockLock(_mDeviceLock);

    IOUSBDevRequest ctlreq;
    ctlreq.bmRequestType = reqType;
    ctlreq.bRequest      = request;
    ctlreq.wValue        = 0;
    ctlreq.wIndex        = 0;
    ctlreq.wLength       = length;
    ctlreq.pData         = data;

    IOReturn ret = _USBDev->DeviceRequest(&ctlreq, timeout, timeout);
    if (ret)
        IOLog("%s :: HCI command request failed with error (0x%x).\n", getName(), ret);

    IOLockUnlock(_mDeviceLock);
    return ret;
}
