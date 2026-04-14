# NABL Debug Initialization Script
# Automatically loads symbols when the loader marker is detected

set pagination off
set disassembly-flavor intel
# -enable-pretty-printing

python
import gdb

LINK_BASE = 0x180000000

def nabl_load_symbols_from_marker():
    try:
        marker = int(gdb.parse_and_eval("*(unsigned long long*)0x10000"))
        if marker != 0xdeadbeef:
            gdb.write(f"[NABL] Marker mismatch (0x{marker:x}), skipping symbol load\n")
            return

        base = int(gdb.parse_and_eval("*(unsigned long long*)0x10008"))
        slide = base - LINK_BASE
        slide_arg = f"-0x{-slide:x}" if slide < 0 else f"0x{slide:x}"

        gdb.write(f"\n[NABL] Loader detected at 0x{base:x}\n")
        gdb.write(f"[NABL] Computing slide: 0x{base:x} - 0x{LINK_BASE:x} = {slide_arg}\n")
        gdb.execute(f"symbol-file build/BOOTX64.debug -o {slide_arg}", from_tty=False)
        gdb.write("[NABL] Symbols loaded\n")
        gdb.write("[NABL] Ready: set breakpoints now (e.g. 'hbreak get_memory_map_stub')\n\n")
    except Exception as e:
        gdb.write(f"[NABL] Failed to load symbols: {e}\n")

# Info for user
gdb.write("\n" + "="*50 + "\n")
gdb.write("NABL Debug Mode\n")
gdb.write("="*50 + "\n")
gdb.write("Waiting for loader marker at 0x10000...\n")
gdb.write("Symbols will load automatically when detected.\n")
gdb.write("="*50 + "\n\n")

end

# Set a write watchpoint that will trigger our hook when marker is written.
# 'awatch' can produce stop events cppdbg labels as "Unknown stopping event".
watch *(unsigned long long*)0x10000
commands
silent
python
nabl_load_symbols_from_marker()
end
delete $bpnum
continue
end
