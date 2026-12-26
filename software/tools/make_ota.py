#!/usr/bin/env python3
"""Pack a compiled LinkIt 7697 firmware into an update package for LHTTPUpdate.

    python3 make_ota.py hexapod7697.ino.bin hexapod-ota.bin

Replaces MediaTek's "FOTA ROM Package" tool, which is no longer available.
The firmware is stored uncompressed.

Format: header (magic, count, 4 descriptors of 8 x u32), SHA-1 of the header,
firmware, SHA-1 of the firmware. All numbers are little endian.
"""
import hashlib
import struct
import sys

MAGIC = 0x004D4D4D
APP_ADDR, APP_SIZE = 0x79000, 0x1ED000      # flash_map.h: CM4_CODE
FOTA_SIZE = 0x18A000                        # flash_map.h: FOTA
FOTA_USABLE = FOTA_SIZE - 0x1000            # last block: status of the update
HEADER_SIZE = 8 + 4 * 32


def pack(app):
    if len(app) < 1024 or len(app) > APP_SIZE:
        raise ValueError('firmware size %d is not plausible' % len(app))
    # the application starts at APP_ADDR: refuse anything else, e.g. a
    # package that was already packed or a boot loader
    if app[:3] == b'MMM':
        raise ValueError('this file is already an update package')
    start = HEADER_SIZE + 20
    header = struct.pack('<2I', MAGIC, 1)
    header += struct.pack('<8I', start, APP_ADDR, len(app), APP_SIZE,
                          start + len(app), 20, 0, 0)
    header = header.ljust(HEADER_SIZE, b'\0')
    package = header + hashlib.sha1(header).digest() + app + hashlib.sha1(app).digest()
    if len(package) > FOTA_USABLE:
        raise ValueError('package too large: %d > %d bytes' % (len(package), FOTA_USABLE))
    return package


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    with open(sys.argv[1], 'rb') as f:
        app = f.read()
    try:
        package = pack(app)
    except ValueError as e:
        sys.exit('Error: %s' % e)
    with open(sys.argv[2], 'wb') as f:
        f.write(package)
    print('%s: %d bytes, firmware %d bytes, SHA-1 %s'
          % (sys.argv[2], len(package), len(app), hashlib.sha1(app).hexdigest()))


if __name__ == '__main__':
    main()
