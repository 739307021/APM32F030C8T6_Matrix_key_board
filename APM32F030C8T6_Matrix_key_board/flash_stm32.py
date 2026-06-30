#!/usr/bin/env python3
"""
STM32F0xx Serial Bootloader Flash Tool
Uses the built-in STM32 bootloader protocol via UART.

Usage:
    python flash_stm32.py <hex_file> [COM_PORT]

Default COM port: COM3 (can be changed below)
"""

import serial
import sys
import time
import os

# ==================== Configuration ====================
DEFAULT_PORT = "COM3"
BAUDRATE = 115200
# =======================================================

# STM32 bootloader commands
CMD_INIT        = 0x7F
CMD_ACK         = 0x79
CMD_NACK        = 0x1F
CMD_GET         = 0x00
CMD_GET_VERSION = 0x01
CMD_GET_ID      = 0x02
CMD_READ_MEMORY = 0x11
CMD_GO          = 0x21
CMD_WRITE_MEMORY = 0x31
CMD_ERASE       = 0x43
CMD_EXT_ERASE   = 0x44
CMD_WRITE_PROTECT     = 0x63
CMD_WRITE_UNPROTECT   = 0x73
CMD_READOUT_PROTECT   = 0x82
CMD_READOUT_UNPROTECT = 0x92


def read_hex_file(filepath):
    """Parse Intel HEX file, return dict {address: [data_bytes]}"""
    segments = {}
    current_seg = None
    extended_addr = 0

    with open(filepath, 'r') as f:
        for line in f:
            line = line.strip()
            if not line.startswith(':'):
                continue

            byte_count = int(line[1:3], 16)
            address = int(line[3:7], 16)
            record_type = int(line[7:9], 16)
            data = bytes.fromhex(line[9:9 + byte_count * 2])

            if record_type == 0x00:  # Data record
                full_addr = extended_addr + address
                if full_addr not in segments:
                    segments[full_addr] = bytearray()
                segments[full_addr].extend(data)
            elif record_type == 0x02:  # Extended segment address
                extended_addr = int.from_bytes(data, 'big') << 4
            elif record_type == 0x04:  # Extended linear address
                extended_addr = int.from_bytes(data, 'big') << 16
            elif record_type == 0x01:  # EOF
                break

    return segments


def wait_for_ack(ser, timeout=1.0):
    """Wait for ACK or NACK byte"""
    start = time.time()
    while time.time() - start < timeout:
        if ser.in_waiting:
            b = ser.read(1)[0]
            if b == CMD_ACK:
                return True
            elif b == CMD_NACK:
                return False
        time.sleep(0.001)
    return False


def send_command(ser, cmd):
    """Send a command byte and its complement"""
    ser.write(bytes([cmd, cmd ^ 0xFF]))


def bootloader_init(ser):
    """Initialize connection with bootloader"""
    # Send 0x7F to auto-detect baudrate
    ser.write(bytes([CMD_INIT]))
    time.sleep(0.1)
    resp = ser.read(1)
    if len(resp) == 0:
        # Try again
        ser.write(bytes([CMD_INIT]))
        time.sleep(0.1)
        resp = ser.read(1)

    if len(resp) == 0:
        print("ERROR: No response from bootloader. Check:")
        print("  1. BOOT0 = HIGH, BOOT1 = LOW")
        print("  2. Reset the MCU")
        print("  3. Correct COM port")
        return False

    if resp[0] == CMD_ACK:
        print("  Bootloader detected (ACK)")
        return True
    elif resp[0] == CMD_NACK:
        print("  Bootloader detected (NACK)")
        return True
    else:
        print(f"  Unexpected response: 0x{resp[0]:02X}")
        return False


def get_version(ser):
    """Get bootloader version"""
    send_command(ser, CMD_GET_VERSION)
    if not wait_for_ack(ser):
        return None
    count = ser.read(1)[0]
    data = ser.read(count + 1)  # +1 for ACK
    version = data[0]
    opt1 = data[1] if len(data) > 1 else 0
    opt2 = data[2] if len(data) > 2 else 0
    return f"{version}.{opt1}.{opt2}"


def get_chip_id(ser):
    """Get chip ID"""
    send_command(ser, CMD_GET_ID)
    if not wait_for_ack(ser):
        return None
    count = ser.read(1)[0]  # should be 2 for STM32F0
    data = ser.read(count + 1)
    pid = (data[0] << 8) | data[1]
    return f"0x{pid:04X}"


def erase_memory(ser, pages=None):
    """Erase flash memory (global erase or page erase)"""
    if pages is None:
        # Global erase (use extended erase command)
        send_command(ser, CMD_EXT_ERASE)
        if not wait_for_ack(ser):
            print("  ERASE NACK (extended)")
            return False

        # Send global mass erase: 0xFFFF
        # XOR checksum
        checksum = 0xFF ^ 0xFF
        ser.write(bytes([0xFF, 0xFF, checksum]))
        if not wait_for_ack(ser, timeout=10.0):
            print("  Global erase failed")
            return False
        print("  Global erase OK")
        return True
    else:
        send_command(ser, CMD_ERASE)
        if not wait_for_ack(ser):
            print("  ERASE NACK")
            return False

        count = len(pages) - 1
        data = bytearray([count])
        data.extend(pages)
        checksum = count
        for p in pages:
            checksum ^= p
        data.append(checksum)

        ser.write(data)
        if not wait_for_ack(ser, timeout=10.0):
            print("  Page erase failed")
            return False
        print(f"  Erased {len(pages)} pages OK")
        return True


def write_memory(ser, address, data):
    """Write data to memory at address"""
    send_command(ser, CMD_WRITE_MEMORY)
    if not wait_for_ack(ser):
        return False

    # Send address (4 bytes) + checksum
    addr_bytes = address.to_bytes(4, 'big')
    checksum = addr_bytes[0] ^ addr_bytes[1] ^ addr_bytes[2] ^ addr_bytes[3]
    ser.write(addr_bytes + bytes([checksum]))
    if not wait_for_ack(ser):
        print(f"  Write address 0x{address:08X} NACK")
        return False

    # Write in chunks (max 256 bytes per write)
    chunk_size = 256
    for i in range(0, len(data), chunk_size):
        chunk = data[i:i + chunk_size]
        n = len(chunk) - 1  # N = count - 1

        ser.write(bytes([n]))
        ser.write(chunk)
        checksum = n
        for b in chunk:
            checksum ^= b
        ser.write(bytes([checksum]))

        if not wait_for_ack(ser, timeout=2.0):
            print(f"  Write data at 0x{address + i:08X} failed")
            return False

    return True


def go_to_app(ser):
    """Jump to application"""
    send_command(ser, CMD_GO)
    if not wait_for_ack(ser):
        return False

    # Send address 0x08000000 + checksum
    addr_bytes = (0x08000000).to_bytes(4, 'big')
    checksum = addr_bytes[0] ^ addr_bytes[1] ^ addr_bytes[2] ^ addr_bytes[3]
    ser.write(addr_bytes + bytes([checksum]))
    return wait_for_ack(ser)


def flash_hex(port, hex_file):
    """Main flash procedure"""
    print("=" * 60)
    print("  STM32F0 Serial Bootloader Flash Tool")
    print("=" * 60)
    print(f"  HEX file : {hex_file}")
    print(f"  COM port : {port}")
    print()

    if not os.path.exists(hex_file):
        print(f"ERROR: File not found: {hex_file}")
        return 1

    segments = read_hex_file(hex_file)
    if not segments:
        print("ERROR: No data in HEX file")
        return 1

    print(f"  Segments : {len(segments)}")
    total_bytes = sum(len(d) for d in segments.values())
    print(f"  Total    : {total_bytes} bytes")
    print()

    try:
        ser = serial.Serial(port, BAUDRATE, parity=serial.PARITY_EVEN, timeout=1)
    except Exception as e:
        print(f"ERROR: Cannot open {port}: {e}")
        print("\nAvailable ports:")
        import serial.tools.list_ports
        for p in serial.tools.list_ports.comports():
            print(f"  {p.device}: {p.description}")
        return 1

    print("--- Step 1: Connect to bootloader ---")
    if not bootloader_init(ser):
        ser.close()
        return 1

    print("\n--- Step 2: Get device info ---")
    ver = get_version(ser)
    print(f"  Bootloader version: {ver}")

    pid = get_chip_id(ser)
    print(f"  Chip ID: {pid}")
    print()

    print("--- Step 3: Erase flash ---")
    if not erase_memory(ser):
        ser.close()
        return 1
    print()

    print("--- Step 4: Write flash ---")
    for addr in sorted(segments.keys()):
        data = bytes(segments[addr])
        # Pad to 4-byte alignment if needed
        if len(data) % 4 != 0:
            pad = 4 - (len(data) % 4)
            data = data + bytes([0xFF] * pad)

        print(f"  Writing 0x{addr:08X} ({len(data)} bytes)...", end=" ")
        if write_memory(ser, addr, data):
            print("OK")
        else:
            print("FAILED")
            ser.close()
            return 1
    print()

    print("--- Step 5: Start application ---")
    if go_to_app(ser):
        print("  Application started!")
    else:
        print("  Warning: GO command NACK")

    ser.close()

    print()
    print("=" * 60)
    print("  Flash complete!")
    print("=" * 60)
    return 0


def main():
    hex_file = "build/APM32F030C8T6_Matrix_key_board.hex"
    port = DEFAULT_PORT

    if len(sys.argv) > 1:
        hex_file = sys.argv[1]
    if len(sys.argv) > 2:
        port = sys.argv[2]

    sys.exit(flash_hex(port, hex_file))


if __name__ == "__main__":
    main()
