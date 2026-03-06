

# Boot chain, architectual

3 layers

```
UEFI firmware
↓
Native loader (C)
↓
Native microkernel core (C/ASM)
↓
Managed runtime (C# VM)
↓
Managed kernel + drivers
```

We cannot start C# directly

Therefore we need a native bootstrap, that wil:

* set CPU mode
* Configures Paging
* setup Interrupt tables
* Registers Memory map
* Detects devices
* Runtime initialises

# What is “Singularity UEFI style?

The most “Singularity-like" approuch would be:

## 1️⃣ UEFI loader does the least possible

UEFI stage:

* loads kernel image (native microkernel)
* Transfers memory map
* Transfers framebuffer info
* ExitBootServices
* Jump

---

## 2️⃣ Native kernel is small and stable

This layer will:

* Initialise paging
* Initialise heap
* Initialise interrupts
* Detect devices (PCI scan)
* Start managed runtime

This is our “Trusted Computing Base”.

--- TODO

## 3️⃣ Managed kernel gets loaded in using assembly

Nu wordt het interessant.

Je hebt twee opties:

---

# Optie A — Kernel als embedded assembly

Native kernel bevat:

* Ingebakken IL image (byte array)
* Mini CLR loader

Bij boot:

* CLR initialiseert
* Assembly wordt gestart

Voordeel:

* Geen FS nodig
* Alles in één image
* Simpel

Nadeel:

* Geen dynamische module loading

---

# Optie B — Loader laadt meerdere modules van disk

UEFI loader:

* Heeft FAT driver (UEFI heeft dat al)
* Laadt:

  * microkernel.bin
  * kernel.csil
  * drivers/*.csil

Geeft pointers door in boot struct.

Native kernel:

* Initialiseert runtime
* Geeft module-lijst door aan CLR
* CLR verifieert assemblies
* Start kernel assembly

Dit lijkt veel meer op Singularity.

---

# Over je filesystem vraag

Je zei:

> mijn bootloader zou al wel een FS driver kunnen hebben

In UEFI heb je al:

* SimpleFileSystem protocol
* FAT ondersteuning

Je hoeft dus geen eigen FS te schrijven in loader.

Je kunt:

* Een vaste directory layout definiëren:

```
/boot/microkernel.bin
/boot/kernel.dll
/boot/drivers/vga.dll
/boot/drivers/pci.dll
```

Loader laadt ze allemaal in memory.

---

# Waar ligt de “root”?

In een Singularity-achtig model:

Root is geen disk pad.

Root is een namespace.

Dus:

* Kernel bepaalt logical root
* Disk driver mount later echte FS

Loader hoeft dat niet te weten.

---

# Over security en contract checks

In Singularity:

* Assemblies werden statisch geverifieerd
* Geen JIT zonder verificatie
* Communication via typed channels

Voor jou betekent dat:

Native laag moet:

* Memory isolation afdwingen
* Paging per process
* Of software isolation model

Maar dat komt NA je runtime.

---

# Wat is architectonisch het meest logisch?

Als je echt die richting op wil:

## Definitief model:

### UEFI loader (C)

* Laadt microkernel.elf
* Laadt managed modules
* Geeft bootinfo struct

### Microkernel (C)

* Paging
* Interrupts
* PCI detectie
* Basis drivers (framebuffer, serial)
* Heap
* CLR initialisatie

### Managed world (C#)

* Kernel services
* Driver model
* Filesystem
* Scheduler
* Security policies

---

# Wat NIET logisch is

* Alles in bootloader stoppen
* VGA driver in UEFI laten draaien
* FS policy in loader bepalen
* Managed runtime in UEFI stage draaien

UEFI moet zo snel mogelijk verlaten worden.

---

# Jouw huidige twijfel is terecht

Je voelt dat je:

* Te laag bezig bent (pixels)
* Terwijl je eigenlijk runtime-architectuur moet ontwerpen

Dat klopt.

Je zit op een kruispunt.

---
