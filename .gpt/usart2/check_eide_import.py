"""Check a CubeMX STM32G431RB Keil project before its first EIDE import."""
import argparse
import re
import sys
from datetime import datetime
from pathlib import Path
from xml.etree import ElementTree as ET


def inspect_project(data):
    root = ET.fromstring(data)
    targets = root.findall("./Targets/Target")
    if len(targets) != 1:
        raise ValueError("仅支持单目标工程。")
    opts = targets[0].find("TargetOption")
    common = opts.find("TargetCommonOption")
    if common.findtext("Device") not in ("STM32G431RBTx", "STM32G431RBT6"):
        raise ValueError("仅支持 STM32G431RBTx 默认布局。")
    cpu = common.findtext("Cpu", "")
    arm = opts.find("TargetArmAds")
    misc = arm.find("ArmAdsMisc")
    if (arm.findtext("LDads/umfTarg") != "1" or arm.findtext("LDads/useFile") != "0"
            or (arm.findtext("LDads/ScatterFile") or "").strip()):
        raise ValueError("检测到非默认链接设置，请保留原工程的分散加载配置。")
    for key, expected in dict(StupSel="8", Ir1Chk="1", Im1Chk="1", Im2Chk="0",
                              Ro1Chk="0", Ro2Chk="0", Ro3Chk="0",
                              Ra1Chk="0", Ra2Chk="0", Ra3Chk="0").items():
        if misc.findtext(key) != expected:
            raise ValueError("检测到自定义存储器配置 " + key)
    mem = misc.find("OnChipMemories")
    fixes = []
    for bank, slot, base, size in (("IROM", "OCR_RVCT4", 0x08000000, 0x20000),
                                   ("IRAM", "OCR_RVCT9", 0x20000000, 0x8000)):
        ranges = re.findall(r"\b" + bank + r"\((0x[\da-f]+)-(0x[\da-f]+)\)", cpu, re.I)
        if len(ranges) != 1 or tuple(int(x, 16) for x in ranges[0]) != (base, base + size - 1):
            raise ValueError("Cpu 中的地址范围与默认布局不一致。")
        for node in (slot, bank):
            for field, expected in (("StartAddress", base), ("Size", size)):
                val = mem.findtext(node + "/" + field)
                if val is None or int(val.strip() or "0", 0) not in (0, expected):
                    raise ValueError("保留已有自定义值 " + node + "/" + field)
                if not int(val.strip() or "0", 0):
                    fixes.append((node, field, f"0x{expected:08X}"))
    for field in ("StartAddress", "Size"):
        if int(mem.findtext("OCR_RVCT5/" + field, "1") or "0", 0):
            raise ValueError("IROM2 已配置，请人工检查。")
    for field in ("Ir2Chk", "hadIROM2"):
        if misc.findtext(field) == "1":
            fixes.append(("ArmAdsMisc", field, "0"))
    return fixes


def main():
    parser = argparse.ArgumentParser(description="导入 EIDE 前检查 STM32G431RB 的 Keil 工程，默认只读。")
    parser.add_argument("project", type=Path, help="CubeMX 生成的 .uvprojx 文件")
    parser.add_argument("--apply", action="store_true", help="备份后补齐缺失的默认内存参数。请先关闭工程。")
    args = parser.parse_args()
    path = args.project.resolve(strict=True)
    if path.suffix.lower() != ".uvprojx":
        raise ValueError("请选择 .uvprojx 文件。")
    data = path.read_bytes()
    fixes = inspect_project(data)
    if not fixes:
        print("工程内存字段已完整。已有 EIDE 配置需要单独检查。")
        return 0
    for node, field, value in fixes:
        print(f"{node}/{field} -> {value}")
    if not args.apply:
        print("仅检查，未写入。关闭工程后加 --apply 可补齐以上字段。")
        return 1
    text = data.decode("utf-8")
    for node, field, value in fixes:
        block = re.findall(fr"<{node}>.*?</{node}>", text, re.S)
        if len(block) != 1:
            raise ValueError("XML 节点不唯一 " + node)
        updated, count = re.subn(fr"<{field}(?:\s*/>|>[^<]*</{field}>)",
                                 f"<{field}>{value}</{field}>", block[0])
        if count != 1:
            raise ValueError("无法定位 " + field)
        text = text.replace(block[0], updated)
    result = text.encode("utf-8")
    if inspect_project(result) or path.read_bytes() != data:
        raise ValueError("校验失败或文件已被其他程序修改。")
    backup = Path(__file__).resolve().parent / "backups"
    backup.mkdir(exist_ok=True)
    saved = backup / (path.name + datetime.now().strftime(".%Y%m%d-%H%M%S-%f.bak"))
    saved.write_bytes(data)
    print("原文件备份", saved)
    path.write_bytes(result)
    print("已补齐 .uvprojx，未修改已有 .eide 配置。")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, ValueError, ET.ParseError, AttributeError) as exc:
        print("无法处理", exc, file=sys.stderr)
        sys.exit(2)
