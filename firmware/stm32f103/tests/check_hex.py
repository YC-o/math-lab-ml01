"""Verify the Lite build's Intel HEX and its exception vectors against the map."""
import re
import sys
from pathlib import Path

image = Path(sys.argv[1])
symbols = image.with_suffix(".map").read_text(encoding="ascii", errors="replace")
mem = {}
base = 0
eof = False
for line in image.read_text("ascii").splitlines():
    assert not eof and line.startswith(":")
    raw = bytes.fromhex(line[1:])
    assert len(raw) == raw[0] + 5 and sum(raw) % 256 == 0
    pos, kind, payload = int.from_bytes(raw[1:3], "big"), raw[3], raw[4:-1]
    if kind == 4:
        base = int.from_bytes(payload, "big") << 16
    elif kind == 0:
        for i, byte in enumerate(payload, pos + base):
            assert 0x08000000 <= i < 0x08010000 and i not in mem
            mem[i] = byte
    elif kind == 1:
        eof = True
    else:
        assert kind == 5
assert eof
for slot, name in [(0, "__initial_sp"), (1, "Reset_Handler"), (15, "SysTick_Handler"),
                   (22, "EXTI0_IRQHandler"), (23, "EXTI1_IRQHandler")]:
    addr = 0x08000000 + slot * 4
    value = int.from_bytes(bytes(mem[addr + i] for i in range(4)), "little")
    match = re.search(r"^\s*" + name + r"\s+(0x[0-9a-fA-F]+)", symbols, re.M)
    assert match and int(match[1], 16) == value
    if not slot:
        assert 0x20000000 < value <= 0x20005000 and value % 8 == 0
    else:
        assert value & 1 and (value - 1) in mem
    print(name, hex(value))
print(len(mem), "bytes, checksums and vectors OK")
