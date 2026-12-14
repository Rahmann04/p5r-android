"""Small, strict reader/writer for Atlus PAK v1/v2/v3 archives.

The layout and alignment rules mirror AtlusFileSystemLibrary's PAKFileSystem.
"""
from __future__ import annotations


def align(value: int, boundary: int) -> int:
    return (value + boundary - 1) // boundary * boundary


def _valid_name(raw: bytes) -> bool:
    if not raw or raw[0] == 0:
        return False
    end = raw.find(b"\0")
    return end < 0 or not any(raw[end:])


def detect_pak(data: bytes):
    if len(data) > 256 and data[0] != 0 and _valid_name(data[:252]):
        length = int.from_bytes(data[252:256], "little", signed=True)
        if 0 <= length < len(data):
            return 1, "little", 252, 0

    for version, record_size, name_size in ((2, 36, 32), (3, 28, 24)):
        if len(data) <= 4 + record_size:
            continue
        for endian in ("little", "big"):
            count = int.from_bytes(data[:4], endian, signed=True)
            if count < 1 or count > 1024 or count * record_size > len(data):
                continue
            if not _valid_name(data[4:4 + name_size]):
                continue
            length = int.from_bytes(data[record_size:record_size + 4], endian, signed=True)
            if length < 0 or length >= len(data):
                swapped = "big" if endian == "little" else "little"
                length = int.from_bytes(data[record_size:record_size + 4], swapped, signed=True)
                if length < 0 or length >= len(data):
                    continue
                endian = swapped
            return version, endian, name_size, count
    raise ValueError("Unsupported or invalid Atlus PAK archive")


def read_pak(data: bytes):
    version, endian, name_size, count = detect_pak(data)
    entries = []
    if version == 1:
        pos = 0
        while pos + 256 <= len(data):
            name = data[pos:pos + 252].split(b"\0", 1)[0].decode("ascii", "replace")
            length = int.from_bytes(data[pos + 252:pos + 256], "little", signed=True)
            if not name:
                break
            start = pos + 256
            if length <= 0 or length > 100 * 1024 * 1024 or start + length > len(data):
                raise ValueError(f"Invalid PAK v1 entry {name!r}: {length}")
            entries.append((name, data[start:start + length]))
            pos = align(start + length, 64)
        return version, endian, name_size, entries

    record_size = name_size + 4
    pos = 4
    for _ in range(count):
        if pos + record_size > len(data):
            raise ValueError("Truncated Atlus PAK entry header")
        name = data[pos:pos + name_size].split(b"\0", 1)[0].decode("ascii", "replace")
        length = int.from_bytes(data[pos + name_size:pos + record_size], endian, signed=True)
        start = pos + record_size
        if not name or length <= 0 or length > 100 * 1024 * 1024 or start + length > len(data):
            raise ValueError(f"Invalid PAK entry {name!r}: {length}")
        entries.append((name, data[start:start + length]))
        pos = start + length
    return version, endian, name_size, entries


def write_pak(version: int, endian: str, name_size: int, entries):
    output = bytearray()
    order = "little" if endian == "little" else "big"
    if version != 1:
        output += len(entries).to_bytes(4, order, signed=True)
    for name, payload in entries:
        encoded = name.encode("ascii")
        if len(encoded) > name_size:
            raise ValueError(f"PAK entry name is too long: {name}")
        if version == 1:
            output += encoded + bytes(252 - len(encoded))
            output += len(payload).to_bytes(4, "little", signed=True)
            output += payload
            output += bytes(align(len(output), 64) - len(output))
        else:
            padded = align(len(payload), 32)
            output += encoded + bytes(name_size - len(encoded))
            output += padded.to_bytes(4, order, signed=True)
            output += payload + bytes(padded - len(payload))
    if version == 1:
        output += bytes(256)
    return bytes(output)


def self_test():
    name = b"etc/field.bf"
    payload = b"FLOWTEST"
    padded = payload + bytes(align(len(payload), 32) - len(payload))
    archive = (1).to_bytes(4, "big", signed=True)
    archive += name.ljust(24, b"\0") + len(padded).to_bytes(4, "big", signed=True) + padded
    version, endian, name_size, entries = read_pak(archive)
    assert (version, endian, name_size) == (3, "big", 24)
    assert entries == [("etc/field.bf", padded)]
    assert read_pak(write_pak(version, endian, name_size, entries))[3] == entries
    print("Amicitia PAK extraction self-test passed")
