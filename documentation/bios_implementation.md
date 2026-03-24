# bios todo (MVP → uitbreidbaar)
Aetherium Higher state/being

- Fase 0: Fundament (boot + kernel readiness)
 Long mode kernel stabiel krijgen (paging, IDT, GDT)
 Memory manager (page allocator + phys/virt mapping)
 Basis interrupt handling (exceptions + IRQ routing)
 Timer (APIC of PIT, maakt niet uit voor nu)
 Debug output (serial of framebuffer)

👉 Doel: stabiele host-omgeving vóór VM

- Fase 1: VMX / Hypervisor core
 Detectie CPU features (VMX support)
 VMX enable (CR4.VMXE)
 VMXON region setup
 VMCS allocatie & lifecycle
 VM entry / VM exit loop
 Basis VM exit logging (debug)

👉 Doel: “lege VM” kunnen starten en exits zien

- Fase 2: Guest geheugen & boot
 Guest RAM alloceren (bijv. 16MB)
 Identity mapping guest physical memory
 IVT (0x0000) initialiseren
 BIOS data area stub
 MBR inladen op 0x7C00
 CPU registers instellen (real mode start)

👉 Doel: CPU start op MBR zonder crash

- Fase 3: VM exits afhandelen (kritisch)
 VM exit reason decoder
 I/O exits (IN/OUT)
 HLT handling
 CPUID handling (masking!)
 Interrupt injection mechanisme

👉 Doel: guest loopt zonder direct te crashen

- Fase 4: BIOS emulatie (minimum viable)
 INT dispatcher
 INT 0x10 → text output
 INT 0x13 → disk read (alleen read eerst)
 INT 0x16 → keyboard input
 Carry flag correct zetten (success/failure)

👉 Doel: DOS bootloader kan praten met “BIOS”

- Fase 5: Disk subsystem
 Disk image loader (.img / .bin)
 CHS → LBA vertaling (minimaal)
 Sector cache (optioneel)
 Drive mapping (0x80 = HDD)

👉 Doel: DOS kan bestanden lezen

- Fase 6: IRQ / timing
 Virtuele PIC model
 IRQ injectie (timer, keyboard)
 Timer tick simulatie (~18.2 Hz voor DOS)
 EOI gedrag correct afhandelen

👉 Doel: DOS hangt niet op timing

- Fase 7: VGA (minimaal)
 Text mode geheugen (0xB8000)
 Render naar jouw framebuffer
 Cursor support (optioneel)

👉 Doel: zichtbaar DOS scherm

- Fase 8: Input
 Keyboard driver (host side)
 Scan code → BIOS mapping
 Key buffer queue

👉 Doel: interactie met DOS

- Fase 9: Stabilisatie
 Debug logs per VM exit
 Edge cases (invalid memory, unknown INT)
 Performance tuning (exit reduction)

- Fase 10: Uitbreidingen
 FAT parsing (sneller dan BIOS disk)
 Protected mode support (voor Win 3.11)
 VGA registers (graphics mode)
 Sound (optioneel, later)

## File structuur

Hou dit strak gescheiden — dit project kan snel exploderen qua complexiteit.

```sh
kernel/
│
├── core/
│   ├── cpu/
│   ├── memory/
│   ├── interrupts/
│   └── scheduler/          (optioneel)
│
├── drivers/
│   ├── timer/
│   ├── keyboard/
│   └── framebuffer/
│
├── vm/
│   ├── vmx/
│   │   ├── vmx_core
│   │   ├── vmcs
│   │   └── vmexit
│   │
│   ├── guest/
│   │   ├── guest_memory
│   │   ├── guest_state
│   │   └── loader (MBR)
│   │
│   ├── bios/
│   │   ├── int_dispatch
│   │   ├── int10_video
│   │   ├── int13_disk
│   │   └── int16_keyboard
│   │
│   ├── devices/
│   │   ├── pic (8259)
│   │   ├── pit (timer)
│   │   ├── disk
│   │   └── vga
│   │
│   └── vm_manager
│
├── fs/
│   └── disk_image
│
└── debug/
    └── logging
```

### Belangrijk? 
🔥 1. Real-mode in VMX (grootste valkuil)
Niet alle CPU’s ondersteunen “unrestricted guest”
Anders moet je:
fake protected mode doen
of CR0/CR4 hacks

👉 Dit is een make-or-break punt

🔥 2. Interrupt chaos
Host interrupts ≠ guest interrupts
Je moet:
isoleren
correct injecteren

👉 Anders random crashes

🔥 3. Timing issues

DOS verwacht:

~18.2 Hz timer (PIT)

Jij hebt:

APIC / HPET

👉 mismatch = freezes / bugs

🔥 4. BIOS gedrag is “vaag”
Veel software verwacht undocumented gedrag
Flags moeten exact kloppen

👉 Vooral bij INT 13h

🔥 5. Memory wrapping (real mode!)
20-bit addressing (A20 line!)
0xFFFF:0xFFFF wrap gedrag

👉 Vergeet dit niet → DOS bugs

🔥 6. CPUID leaks

Guest mag niet zien:

dat hij in VM draait

👉 Mask CPUID responses

🔥 7. Stack / segment bugs

Real mode gebruikt:

segment:offset

👉 makkelijk om verkeerd te rekenen

🔥 8. Windows 3.11 onderschatting
gebruikt protected mode
verwacht drivers
complex memory model

👉 Eerst DOS perfect krijgen

🧠 DESIGN PRINCIPES (heel belangrijk)
✔ Modulariteit

BIOS, devices, VM → los houden
➡️ anders niet uitbreidbaar

✔ Deterministische VM exits

Elke exit moet:

voorspelbaar
gelogd
✔ Minimal first

Niet meteen:

VGA graphics
sound
netwerk
✔ Debug-first development
serial logging verplicht
VM state dumps
🎯 Samenvatting

Je bouwt in fases:

VMX skeleton
Real-mode DOS boot
BIOS emulatie
Devices + IRQ
Stabilisatie
(optioneel) Windows 3.11

## Interactie met host
A. I/O ports (aanrader voor DOS)

Klassieke aanpak:

Gebruik ongebruikte I/O poorten (bijv. 0xE0–0xEF)
DOS driver doet IN / OUT
VM exit → jij handelt het af

👉 Voordelen:

simpel
authentiek (past bij DOS)
makkelijk te debuggen
🔹 B. Memory-mapped interface
gedeeld geheugenblok
driver schrijft commands
hypervisor leest

👉 Complexer, minder “DOS-achtig”

🔹 C. Software interrupt (INT xx)
custom interrupt (bijv. INT 0x60)

👉 Werkt, maar:

minder flexibel
voelt meer als BIOS hack


## Framebuffer

Bonus: UX ideeën (sterk)

Je kunt iets bouwen wat DOS nooit had:

hotkey (bijv. Ctrl+Alt+N) → hypervisor menu
disk browser
memory inspector
debug console