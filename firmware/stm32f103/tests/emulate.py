"""Execute ARMCC App entry points from a verified HEX. No device or peripheral access."""
import re
import runpy
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "host-build/rc-emulation"))
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS, UC_HOOK_MEM_WRITE, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                              UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR,
                              UC_ARM_REG_PC, UC_CPU_ARM_CORTEX_M3)

checked = runpy.run_path(str(root / "tests/check_hex.py"))
symbols, mem = checked["symbols"], checked["mem"]
preview = Path(sys.argv[2]).read_bytes()
assert len(preview) == 12*1024


def address(name):
    return int(re.search(r"^\s*" + name + r"\s+(0x\w+)", symbols, re.M)[1], 16)


flash, ram, stop = 0x08000000, 0x20000000, 0x0800fff0
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
cpu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M3)
cpu.mem_map(flash, 65536)
cpu.mem_map(ram, 20480)
cpu.mem_write(flash, bytes(mem[i] for i in range(flash, max(mem)+1)))
# This project links one uncompressed RW section directly after ER_FLASH.
ro_size = int(re.search(r"Execution Region ER_FLASH .*?Size: (0x\w+)", symbols)[1], 16)
cpu.mem_write(ram, bytes(cpu.mem_read(flash+ro_size, len(mem)-ro_size)))
app, frame, sp = address("app"), address("frame"), address("__initial_sp")
deepest = {}


def monitor(uc, access, addr, size, data, context):
    if addr >= address_stack:
        deepest[current] = max(deepest.get(current, 0), sp-addr)


address_stack = address("Stack_Mem")
cpu.hook_add(UC_HOOK_MEM_WRITE, monitor, begin=address_stack, end=sp-1)


def call(name, *args):
    global current
    current = name
    for reg, val in zip((UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3), args):
        cpu.reg_write(reg, val & 0xffffffff)
    cpu.reg_write(UC_ARM_REG_LR, stop+1)
    cpu.reg_write(UC_ARM_REG_SP, sp-8)
    cpu.mem_write(sp-8, bytes(8))  # final two App_Draw arguments
    cpu.emu_start(address(name), stop, count=2000000)
    assert cpu.reg_read(UC_ARM_REG_PC) == stop and cpu.reg_read(UC_ARM_REG_SP) == sp-8
    assert cpu.mem_read(address_stack-16,16) == bytes(16)


def events(*keys):
    for key in keys:
        call("App_Input", app, key)


def compare(i):
    call("App_Draw", app, frame, 4, 0)
    result = cpu.mem_read(frame, 1024)
    assert result == preview[i*1024:(i+1)*1024], f"frame {i}"


def start(n, *types):
    call("App_Init", app)
    events(2, *([1]*(n-1)), 2)
    for kind in types:
        events(*([1]*kind), 2)


about = Path(sys.argv[2]).with_name("about.bin").read_bytes()
call("App_Init", app)
compare(0)
events(1)
for back in (2, 7):  # short PB11 and PB15
    events(2)
    call("App_Draw", app, frame, 4, 0)
    assert cpu.mem_read(frame, 1024) == about, "ABOUT"
    events(back, -1)
    compare(0)
    events(1)
events(-1)
print("Cortex-M3 HEX: ABOUT V1.0 and both return paths matched")
events(2,-1)
compare(1)
events(2,2,1)
compare(2)
events(2,-1,2)
compare(3)
events(3)
compare(4)
events(3)
compare(5)
events(8)
compare(6)
start(3,1,1,1)
for index in range(3):
    events(*([-1]*11),7,*([-1]*10),7,*([-1]*10))
    if index < 2:
        events(3)
events(2,2,8)
compare(7)
start(2,1,1)
compare(8)
start(1,2)
compare(9)
start(2,1,2)
events(4,-1,-1,-1)
compare(10)
start(2,0,2)
events(-1,3,-1)
compare(11)
# Count executed instructions on two selected paths, not cycles or board time.
instructions = 0


def count(uc, pc, size, context):
    global instructions
    instructions += 1


start(3,1,2,0)
events(4,-1,-1)
cpu.hook_add(UC_HOOK_CODE, count)
cpu.ctl_flush_tb()  # include blocks translated during the frame comparisons
events(-1)  # y=x^2-3, y=1/x and y=x
print("3-root App_Input instructions:", instructions)
instructions = 0
call("App_Draw", app, frame, 4, 0)
print("3-curve App_Draw instructions:", instructions)
print("Cortex-M3 HEX: 12/12 host frames matched. Observed stack writes (including 8 B args):", deepest)
