# Fase 0 — Fundament (boot + kernel readiness)
 Long mode kernel stabiel krijgen (paging, IDT, GDT)
 Memory manager (page allocator + phys/virt mapping)
 Basis interrupt handling (exceptions + IRQ routing)
 Timer (APIC of PIT, maakt niet uit voor nu)
 Debug output (serial of framebuffer)

 Doel: stabiele host-omgeving vóór VM

 - relocate IDT, GDT and clean init
 - Extended debug output: make debug-aetherium CFLAGS+=' -DTEST' (#if defined(TEST) )
 - Exceptions (#DE, #UD, #PF, enz.)
   - PIC initialiseren en remappen (meestal naar IRQ's 32–47)
   - PIT-timer via PIC
   - Keyboard IRQ via PIC
   - Algemene IRQ-afhandeling
   - APIC ontdekken via ACPI/MP tables
   - Local APIC activeren
   - I/O APIC configureren
   - PIC uitschakelen
   - SMP (meerdere cores)
 - fix terminal
 - extract aetherium into own repo

# Fase 1 — VMX / Hypervisor core
 Detectie CPU features (VMX support)
 VMX enable (CR4.VMXE)
 VMXON region setup
 VMCS allocatie & lifecycle
 VM entry / VM exit loop
 Basis VM exit logging (debug)

Doel: “lege VM” kunnen starten en exits zien

# Fase 2 — Guest geheugen & boot
 Guest RAM alloceren (bijv. 16MB)
 Identity mapping guest physical memory
 IVT (0x0000) initialiseren
 BIOS data area stub
 MBR inladen op 0x7C00
 CPU registers instellen (real mode start)

Doel: CPU start op MBR zonder crash

# Fase 3 — VM exits afhandelen (kritisch)
 VM exit reason decoder
 I/O exits (IN/OUT)
 HLT handling
 CPUID handling (masking!)
 Interrupt injection mechanisme

Doel: guest loopt zonder direct te crashen

# Fase 4 — BIOS emulatie (minimum viable)
 INT dispatcher
 INT 0x10 → text output
 INT 0x13 → disk read (alleen read eerst)
 INT 0x16 → keyboard input
 Carry flag correct zetten (success/failure)

Doel: DOS bootloader kan praten met “BIOS”

# Fase 5 — Disk subsystem
 Disk image loader (.img / .bin)
 CHS → LBA vertaling (minimaal)
 Sector cache (optioneel)
 Drive mapping (0x80 = HDD)

Doel: DOS kan bestanden lezen

# Fase 6 — IRQ / timing
 Virtuele PIC model
 IRQ injectie (timer, keyboard)
 Timer tick simulatie (~18.2 Hz voor DOS)
 EOI gedrag correct afhandelen

Doel: DOS hangt niet op timing

# Fase 7 — VGA (minimaal)
 Text mode geheugen (0xB8000)
 Render naar jouw framebuffer
 Cursor support (optioneel)

Doel: zichtbaar DOS scherm

# Fase 8 — Input
 Keyboard driver (host side)
 Scan code → BIOS mapping
 Key buffer queue

Doel: interactie met DOS

# Fase 9 — Stabilisatie
 Debug logs per VM exit
 Edge cases (invalid memory, unknown INT)
 Performance tuning (exit reduction)

# Fase 10 — Uitbreidingen
 FAT parsing (sneller dan BIOS disk)
 Protected mode support (voor Win 3.11)
 VGA registers (graphics mode)
 Sound (optioneel, later)


# Documentation

Ran terminal command:  which doxygen

Doxygen likely isn't installed. You'd need to:

1. **Install Doxygen** (depends on your distro):
   ```bash
   sudo apt install doxygen graphviz  # Ubuntu/Debian
   sudo dnf install doxygen graphviz  # Fedora
   ```

2. **Create a `Doxyfile`** in your workspace root with basic settings like:
   ```
   PROJECT_NAME = Aetherium
   INPUT = aetherium/
   OUTPUT_DIRECTORY = docs/
   GENERATE_HTML = YES
   ```

3. **Run `doxygen Doxyfile`** to generate HTML in `docs/`.

## What to document

en (/** */) for:

Public function signatures
Struct/enum definitions
Macro definitions
Anything users of your API need to know
Use regular comments (//) for:

Implementation details inside functions
Local logic, loops, conditionals
Explanation of "why", not "what the API does"