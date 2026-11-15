"""Write a copy of the original abh.exe that runs without a HASP key.

The dongle library linked after LIBCD (see docs/libraries.md) reads a 56-byte
block from the key and copies the strings in it into a record at 0xA0A8F8:

    +0x00  present flag (set by the caller when the read succeeds)
    +0x01  game     6 chars  "ALIENS"
    +0x08  version  3 chars  "1.0"
    +0x0C  region   2 chars  "US" or "JP"
    +0x10  field 1  4 chars  (not used by the game)
    +0x15  field 2  3 chars  (not used)
    +0x19  field 3  1 char   (not used)

The caller clears the record before the read, so every string is already
terminated. The read itself (0x4AF7D0) is replaced by code that stores the
three strings the game checks and returns 1, as if a key had answered.
DongleGetNumber's key-ID query (0x4AF740, service 6) is replaced by
"return 0"; the game stores the number but never uses it.

Nothing else changes, so the patched copy can be run next to build/abh.exe
to compare behaviour.

usage: patch_dongle.py IN.exe OUT.exe [US|JP]
"""
import struct
import sys

READ_KEY = 0x4AF7D0
KEY_ID = 0x4AF740

# Expected original bytes, checked before patching.
READ_KEY_ORIG = bytes.fromhex("81ec80000000b91c000000")  # sub esp,80h; mov ecx,1Ch
KEY_ID_ORIG = bytes.fromhex("83ec108d44240c")  # sub esp,10h; lea eax,[esp+0Ch]


def read_key_patch(region):
    r = region.encode("ascii")
    return (
        bytes.fromhex("8b442404")                 # mov eax, [esp+4]  (record)
        + bytes.fromhex("c74001") + b"ALIE"       # mov dword [eax+1], "ALIE"
        + bytes.fromhex("66c74005") + b"NS"       # mov word  [eax+5], "NS"
        + bytes.fromhex("66c74008") + b"1."       # mov word  [eax+8], "1."
        + bytes.fromhex("c6400a") + b"0"          # mov byte  [eax+0Ah], "0"
        + bytes.fromhex("66c7400c") + r           # mov word  [eax+0Ch], region
        + bytes.fromhex("b001")                   # mov al, 1
        + bytes.fromhex("c3")                     # ret
    )


KEY_ID_PATCH = bytes.fromhex("33c0c3")            # xor eax, eax; ret


def file_offset(data, va):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    base = struct.unpack_from("<I", data, pe + 0x34)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsize = struct.unpack_from("<H", data, pe + 20)[0]
    sec = pe + 24 + optsize
    rva = va - base
    for i in range(nsec):
        vsize, vaddr, rawsize, rawptr = struct.unpack_from("<IIII", data, sec + i * 40 + 8)
        if vaddr <= rva < vaddr + max(vsize, rawsize):
            return rawptr + rva - vaddr
    raise ValueError("address 0x%X is not in any section" % va)


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__.strip().splitlines()[-1])
    src, dst = sys.argv[1], sys.argv[2]
    region = sys.argv[3].upper() if len(sys.argv) == 4 else "US"
    if region not in ("US", "JP"):
        sys.exit("region must be US or JP")

    data = bytearray(open(src, "rb").read())
    at = file_offset(data, READ_KEY)
    if data[at:at + len(READ_KEY_ORIG)] != READ_KEY_ORIG:
        sys.exit("0x%X does not hold the expected code; is this the Dec 2006 abh.exe?" % READ_KEY)
    patch = read_key_patch(region)
    data[at:at + len(patch)] = patch

    at = file_offset(data, KEY_ID)
    if data[at:at + len(KEY_ID_ORIG)] != KEY_ID_ORIG:
        sys.exit("0x%X does not hold the expected code" % KEY_ID)
    data[at:at + len(KEY_ID_PATCH)] = KEY_ID_PATCH

    open(dst, "wb").write(data)
    print("wrote %s (region %s)" % (dst, region))


if __name__ == "__main__":
    main()
