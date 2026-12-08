/*
 *
 * Copyright (C) 2012-2016 by EMlyDinEsHMG
 * Copyright (c) 2026 inecr
 *
 * Bluetooth Firmware Uploader v3.1 for Mac OSX
 *
 * Patches Atheros AR3011/AR3012 Bluetooth controller firmwares
 * which is needed for these Bluetooth controllers to identify as Bluetooth device and
 * to work with Apple Bluetooth drivers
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

#ifndef __BTFirmwareUploader__
#define __BTFirmwareUploader__

#include <IOKit/IOLib.h>
#include <IOKit/usb/USBSpec.h>
#include <IOKit/usb/IOUSBDevice.h>
#include <IOKit/usb/IOUSBInterface.h>

#define USB_CNTRL_REQ_TIMEOUT   5000
#define BULK_SIZE               1024
#define FW_HDR_SIZE             20

// AR3011 / AR3012
#define USB_REQ_GET_STATE       0x05
#define USB_FIRMWARE_RAM_MODE   0x0b
#define BTUSB_ATH3011           "AR3011"
#define BTUSB_ATH3012           "AR3012"

#define ATH3K_DNLOAD            0x01
#define ATH3K_SET_NORMAL_MODE   0x07
#define ATH3K_GETVERSION        0x09
#define USB_REG_SWITCH_VID_PID  0x0a

#define ATH3K_MODE_MASK         0x3F
#define ATH3K_NORMAL_MODE       0x0E
#define ATH3K_PATCH_UPDATE      0x80
#define ATH3K_SYSCFG_UPDATE     0x40

#define ATH3K_XTAL_FREQ_26M     0x00
#define ATH3K_XTAL_FREQ_40M     0x01

struct ath3k_version {
    unsigned int    rom_version;
    unsigned int    build_version;
    unsigned int    ram_version;
    unsigned char   ref_clock;
    unsigned char   reserved[0x07];
};

class BTFirmwareUploader : public IOService
{
    OSDeclareDefaultStructors(BTFirmwareUploader)

protected:
    uint64_t        _now;
    IOLock*         _mDeviceLock;
    IOUSBDevice*    _USBDev;
    IOUSBInterface* _USBDevIntf;
    IOUSBPipe*      _USBOutPipe;

    UInt16  _wOutPipe;
    UInt32  _productID, _vendorID;
    char    _writeBuffer[BULK_SIZE]; // Keep off kernel stack to avoid KP

    bool    _useCtrlPipe;
    bool    _isAR3012Bluetooth;
    bool    _useLinuxFw;
    UInt8   _ath3kWinFw;

private:
    bool        isUnsupportedOSXVersion();
    bool        ReadPlistConfig();
    bool        processAth3kFwUpdate();
    bool        ath3012PatchAndSysConfig(bool patchFw);
    bool        ath3012SetNormalMode();
    bool        uploadFirmware(const char *label, unsigned char *buf, unsigned int size);

    IOReturn    initializeUSBDevice();
    IOReturn    findInterface();
    IOReturn    findPipes();
    IOReturn    writeFirmwareToDevice(unsigned char* fwBuffer, UInt32 buffer_size);
    IOReturn    sendHCICommandRequest(UInt8 reqType, UInt8 request, void* data, UInt16 length, UInt16 timeout);

public:
    virtual bool    init(OSDictionary *propTable);
    virtual bool    start(IOService *provider);
    virtual bool    terminate(IOOptionBits options = 0);
    virtual void    free();
};

#endif
