# Woody Woodpacker - Binary Format Cheatsheet

A comprehensive reference guide for understanding ELF and PE binary formats, memory layouts, and how the packer works.

---

## Table of Contents

1. [ELF Format](#elf-format)
   - [ELF Header](#elf-header)
   - [Program Headers](#program-headers)
   - [Load Segments & The Hull](#load-segments--the-hull)
   - [brk and Memory Layout](#brk-and-memory-layout)
2. [PE Format](#pe-format)
   - [PE Header Structure](#pe-header-structure)
   - [Section Headers](#section-headers)
   - [Memory Layout](#pe-memory-layout)
3. [Woody Woodpacker Architecture](#woody-woodpacker-architecture)

---

## ELF Format

### ELF Header

The ELF header is located at the beginning of the file (offset 0) and describes the overall structure:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         ELF64 Header (64 bytes)                             │
├─────────────────────────────────────────────────────────────────────────────┤
│  Offset  │  Size  │  Field          │  Description                          │
├──────────┼────────┼─────────────────┼───────────────────────────────────────┤
│  0x00    │  4     │  e_ident[0-3]   │  Magic: 0x7f 'E' 'L' 'F'               │
│  0x04    │  1     │  e_ident[4]     │  Class: 1=32-bit, 2=64-bit           │
│  0x05    │  1     │  e_ident[5]     │  Data: 1=LSB(little), 2=MSB(big)     │
│  0x06    │  1     │  e_ident[6]     │  Version: 1 (current)                │
│  0x07    │  1     │  e_ident[7]     │  OS/ABI: 0=System V                  │
│  0x08    │  1     │  e_ident[8]     │  ABI Version                           │
│  0x09    │  7     │  e_ident[9-15]  │  Padding (reserved)                  │
├──────────┼────────┼─────────────────┼───────────────────────────────────────┤
│  0x10    │  2     │  e_type         │  Type: 1=REL, 2=EXEC, 3=DYN, 4=CORE   │
│  0x12    │  2     │  e_machine      │  Architecture: 3=x86, 62=x86_64     │
│  0x14    │  4     │  e_version      │  Version: 1 (current)                │
│  0x18    │  8     │  e_entry        │  Entry point virtual address          │
│  0x20    │  8     │  e_phoff        │  Program header table offset          │
│  0x28    │  8     │  e_shoff        │  Section header table offset          │
│  0x30    │  4     │  e_flags        │  Processor-specific flags             │
│  0x34    │  2     │  e_ehsize       │  ELF header size (64 bytes)           │
│  0x36    │  2     │  e_phentsize    │  Program header entry size (56)       │
│  0x38    │  2     │  e_phnum        │  Number of program headers            │
│  0x3A    │  2     │  e_shentsize    │  Section header entry size (64)       │
│  0x3C    │  2     │  e_shnum        │  Number of section headers              │
│  0x3E    │  2     │  e_shstrndx     │  Section name string table index        │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### Key ELF Types (e_type)

| Value | Name | Description |
|-------|------|-------------|
| 1 | `ET_REL` | Relocatable file (object file `.o`) |
| 2 | `ET_EXEC` | Executable file (fixed address) |
| 3 | `ET_DYN` | Shared object (can be PIE executable) |
| 4 | `ET_CORE` | Core dump |

**Important**: PIE executables have `e_type = ET_DYN` and typically start at vaddr 0.

---

### Program Headers

Program headers tell the loader how to create the process memory image:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    ELF64 Program Header (56 bytes)                          │
├─────────────────────────────────────────────────────────────────────────────┤
│  Offset  │  Size  │  Field      │  Description                              │
├──────────┼────────┼─────────────┼───────────────────────────────────────────┤
│  0x00    │  4     │  p_type     │  Segment type (see below)                 │
│  0x04    │  4     │  p_flags    │  Flags: R=4, W=2, X=1                     │
│  0x08    │  8     │  p_offset   │  Offset in file                           │
│  0x10    │  8     │  p_vaddr    │  Virtual address in memory                │
│  0x18    │  8     │  p_paddr    │  Physical address (unused)                │
│  0x20    │  8     │  p_filesz   │  Size in file (may be < memsz)            │
│  0x28    │  8     │  p_memsz    │  Size in memory (includes BSS)            │
│  0x30    │  8     │  p_align    │  Alignment (0/1 = no alignment)           │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### Program Header Types (p_type)

| Value | Name | Purpose |
|-------|------|---------|
| 0 | `PT_NULL` | Unused entry |
| 1 | `PT_LOAD` | Loadable segment (code/data) |
| 2 | `PT_DYNAMIC` | Dynamic linking info |
| 3 | `PT_INTERP` | Path to interpreter (ld-linux.so) |
| 4 | `PT_NOTE` | Auxiliary info |
| 5 | `PT_SHLIB` | Reserved |
| 6 | `PT_PHDR` | Program header table location |
| 7 | `PT_TLS` | Thread-local storage |
| 0x6474e551 | `PT_GNU_STACK` | Stack permissions (NX bit) |
| 0x6474e552 | `PT_GNU_RELRO` | RELRO (read-only after reloc) |

#### Segment Flags (p_flags)

| Value | Flag | Meaning |
|-------|------|---------|
| 1 | `PF_X` | Execute |
| 2 | `PF_W` | Write |
| 4 | `PF_R` | Read |

Common combinations:
- `PF_R` (4) = Read-only data
- `PF_R | PF_X` (5) = Code segment
- `PF_R | PF_W` (6) = Data segment
- `PF_R | PF_W | PF_X` (7) = Everything (rare, security risk)

---

### Load Segments & The Hull

#### What are Load Segments?

`PT_LOAD` segments are the parts of the binary that get mapped into memory:

```
File Layout:                          Memory Layout:
┌────────────────────┐                ┌──────────────────────┐
│  ELF Header        │                │                      │
├────────────────────┤                │  [Stack]  (grows ↓)  │ High addresses
│  Program Headers   │                │        ┌───┐         │
├────────────────────┤                │        │   │         │
│                    │                │   ┌────┴───┴────┐    │
│  [LOAD 0] Code     │────mmap───────→│   │  PT_LOAD 0  │    │ 0x400000
│  (R-X)             │   p_vaddr      │   │  (R-X)      │    │ (typical)
│  p_offset          │                │   └─────────────┘    │
│  p_filesz          │                │                      │
│                    │                │   ┌─────────────┐    │
│  [LOAD 1] Data     │────mmap───────→│   │  PT_LOAD 1  │    │ 0x600000
│  (RW-)             │                │   │  (RW-)      │    │
│  BSS zero-fill ────┼─→ p_memsz      │   │  BSS area   │←───┘ zero-filled
│  (p_memsz>filesz)  │                │   └─────────────┘    │
└────────────────────┘                │                      │
                                      │  [Heap]   (grows ↑)  │
                                      │        ┌───┐         │
                                      │        │   │         │
                                      └────────┴───┴─────────┘ Low addresses
```

#### The Convex Hull

The **hull** is the contiguous memory region spanning from the lowest to highest address covered by all `PT_LOAD` segments:

```
          Segment 0           Gap           Segment 1
       ┌──────────┐                      ┌──────────┐
       │  R-X     │  ................    │  RW-     │
       │  Code    │       unused         │  Data    │
       │ [0x4000] │                      │ [0xB000] │
       └──────────┘                      └──────────┘
            ▲                                      ▲
    hull_start                                hull_end
       │                                            │
       └────────────────────────────────────────────┘
                    THE HULL (convex hull)
                  (hull_end - hull_start bytes)
```

**Key insight**: Even if segments are disjoint in memory, the kernel reserves the entire hull. This is crucial for understanding `brk` behavior.

#### Calculating the Hull

```c
hull_start = min(p_vaddr of all PT_LOAD segments)
hull_end   = max(p_vaddr + p_memsz of all PT_LOAD segments)
hull_size  = hull_end - hull_start

// Example:
// Segment 0: vaddr=0x4000, memsz=0x1000 → ends at 0x5000
// Segment 1: vaddr=0xB000, memsz=0x2000 → ends at 0xD000
// hull_start = 0x4000, hull_end = 0xD000, hull_size = 0x9000
```

---

### brk and Memory Layout

#### What is brk?

The **program break** (`brk`) is the end of the data segment (heap). It's the boundary between:
- **Allocated heap memory** (below brk)
- **Unmapped wilderness** (above brk)

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     Linux Process Memory Layout (x64)                       │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  0x7fff_ffff_ffff  ┌─────────────────────────────────────┐  Stack Top      │
│        ↓           │         [Stack]                       │  (argv, envp)   │
│                    │         grows downward                │                 │
│                    │                                     │                 │
│                    │                                     │                 │
│        ↓           │                                     │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Memory Mapping Region]     │  mmap() returns │
│                    │         (shared libs, etc.)         │  addresses here │
│                    ├─────────────────────────────────────┤                 │
│                    │                                     │                 │
│                    │         [Heap]                      │  malloc() uses  │
│                    │         grows upward ↑                │  sbrk/brk       │
│                    │                                     │                 │
│     brk ────────→  ├─────────────────────────────────────┤  Program Break  │
│                    │  ↑  Unmapped wilderness (no access)   │  (end of heap)  │
│                    │                                     │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [BSS]                       │  Zero-filled    │
│                    │         (uninitialized data)        │  on load        │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Data]                      │  Initialized    │
│                    │         (global vars)               │  from file      │
│   PT_LOAD          ├─────────────────────────────────────┤                 │
│   (RW-)            │                                     │                 │
│                    │         [Code]                      │  Program text   │
│                    │         (R-X)                       │  from file      │
│   PT_LOAD          ├─────────────────────────────────────┤                 │
│   (R-X)            │                                     │                 │
│                    │                                     │                 │
│  0x0040_0000       └─────────────────────────────────────┘  Typical base   │
│                                                             (non-PIE)       │
│                                                                             │
│  0x0000_0000       [Reserved - kernel space, inaccessible]                   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### The brk Problem in Packing

When packing a binary, we face a critical issue:

```
Original Guest (standalone):
┌────────────────────────────────────┐
│  Guest binary hull                 │
│  ┌────────┬────────┬────────┐     │
│  │ LOAD 0 │  GAP   │ LOAD 1 │     │
│  │ (code) │        │ (data) │     │
│  └────────┘        └────────┘     │
│         ↑                          │
│    brk starts here                 │
│    (kernel knows this)             │
└────────────────────────────────────┘

Packed Binary (problematic approach):
┌─────────────────────────────────────────────────────────┐
│  Packed hull (includes packer + guest)                  │
│  ┌────────┬────────┬────────┬────────┬────────┐          │
│  │ Packer │ Guest  │  GAP   │ Guest  │ Guest │          │
│  │ Code   │ (enc)  │        │ Code   │ Data  │          │
│  └────────┘        │        └────────┘        │          │
│         ↑                                        ↑      │
│    brk starts here!                     brk should be │
│    (kernel sets this)                   here for guest │
└─────────────────────────────────────────────────────────┘

PROBLEM: Guest's brk is wrong! Guest code expects heap to start
         at its original hull_end, but brk is at packer's hull_end.
```

#### Woody Woodpacker's Solution: The BRK Extension Segment

When the guest's hull extends beyond the packer's hull, we add a special `PT_LOAD` segment to reserve memory:

```
Packed Binary (with BRK extension):
┌─────────────────────────────────────────────────────────────────────────┐
│                         VIRTUAL ADDRESS SPACE                         │
├─────────────────────────────────────────────────────────────────────────┤
│                                                                         │
│  PACKER'S HULL (fixed addresses, matches guest's layout)                │
│  ┌─────────────┬─────────────────┬─────────────────┐                  │
│  │  PHDR table   │    stage1       │  BRK extension  │  ← if needed     │
│  │  (always at   │   (loader for   │  (PT_LOAD with  │                  │
│  │   base)       │    stage2)      │   filesz=0)     │                  │
│  │               │                 │   Reserves gap  │                  │
│  └─────────────┴─────────────────┴─────────────────┘                  │
│           ↑                                                             │
│      brk here (correct for guest!)                                      │
│                                                                         │
│  (gap reserved by BRK segment)                                        │
│                                                                         │
│                         GUEST HULL (original binary)                    │
│                              ↓                                        │
│                         ┌─────────────────┐                             │
│                         │     Guest       │  ← loaded later by stage2   │
│                         │  (decrypted)    │                             │
│                         └─────────────────┘                             │
│                              ↑                                          │
│                         guest's hull_end                                │
│                                                                         │
└─────────────────────────────────────────────────────────────────────────┘
```

The BRK extension segment is created when:

```c
need_brk_phdr = (guest_aligned_end > stage1_aligned_end);

// BRK segment spans:
p_vaddr  = stage1_aligned_end;
p_memsz  = guest_aligned_end - stage1_aligned_end;
p_filesz = 0;  // No file backing - just reserves memory
p_flags  = PF_R | PF_W;  // Read/write
```

This ensures the kernel sets `brk` to the correct position for the guest, even though the guest code/data isn't loaded yet (stage2 will load it later).

---

## PE Format

### PE Header Structure

PE files have a more complex header structure:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                        PE File Structure Overview                           │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  0x00              ┌─────────────────────────┐                              │
│                    │     DOS Header (64B)    │                              │
│                    │  e_magic = "MZ" (0x5A4D)│ ← Old MS-DOS compatibility   │
│                    │  e_lfanew → ──────┐     │                              │
│  0x40              ├───────────────────┼─────┤                              │
│                    │    DOS Stub         │     │ ← "This program cannot be  │
│                    │  (variable size)    │     │   run in DOS mode"         │
│                    │                     │     │                            │
│        ┌───────────┼─────────────────────┘     │                            │
│        ↓          ├───────────────────────────┤                            │
│  e_lfanew →       │  PE Signature (4B)        │ ← "PE\0\0" (0x4550)         │
│                   │  (usually at 0x80 or 0x200)│                            │
│                   ├───────────────────────────┤                            │
│                   │  COFF File Header (20B)   │                            │
│                   │  - Machine type             │                            │
│                   │  - Number of sections       │                            │
│                   │  - Time stamp               │                            │
│                   │  - Characteristics          │                            │
│                   ├───────────────────────────┤                            │
│                   │  Optional Header            │                            │
│                   │  (variable size, ~224B+)    │                            │
│                   │  - Magic (0x10b/0x20b)      │                            │
│                   │  - Entry point RVA          │                            │
│                   │  - ImageBase                  │ ← Preferred load addr  │
│                   │  - SectionAlignment           │ ← Memory alignment     │
│                   │  - FileAlignment              │ ← File alignment       │
│                   │  - Stack/Heap reserve/commit  │                            │
│                   │  - Data directories[16]       │                            │
│                   ├───────────────────────────┤                            │
│                   │  Section Headers (40B each)│                            │
│                   │  - Name[8]                  │                            │
│                   │  - VirtualAddress           │ ← RVA in memory          │
│                   │  - SizeOfRawData            │ ← Size in file           │
│                   │  - PointerToRawData         │ ← Offset in file         │
│                   │  - Characteristics          │ ← Permissions            │
│                   ├───────────────────────────┤                            │
│                   │       Section 1           │ ← Code, data, etc.       │
│                   │       Section 2             │                            │
│                   │       ...                   │                            │
│                   └───────────────────────────┘                            │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### DOS Header

```c
typedef struct {
    uint16_t e_magic;       // "MZ" (0x5A4D)
    ...                     // Various DOS fields (mostly ignored)
    uint32_t e_lfanew;      // Offset to PE signature (crucial!)
} t_pe_dos_header;
```

The `e_lfanew` field is the only field modern Windows cares about - it points to the PE signature.

### COFF File Header

```c
typedef struct {
    uint16_t Machine;           // Target architecture
    uint16_t NumberOfSections;  // Number of section headers
    uint32_t TimeDateStamp;     // Build timestamp
    uint32_t PointerToSymbolTable;  // Debug symbols (rarely used)
    uint32_t NumberOfSymbols;
    uint16_t SizeOfOptionalHeader;  // Size of optional header
    uint16_t Characteristics;   // File attributes
} t_pe_coff_header;
```

#### Machine Types

| Value | Architecture |
|-------|--------------|
| 0x014c | x86 (32-bit) |
| 0x8664 | x64 (AMD64) |
| 0x01c0 | ARM |
| 0xaa64 | ARM64 |

#### Characteristics Flags

| Flag | Value | Meaning |
|------|-------|---------|
| `IMAGE_FILE_EXECUTABLE_IMAGE` | 0x0002 | File is executable |
| `IMAGE_FILE_32BIT_MACHINE` | 0x0100 | 32-bit word machine |
| `IMAGE_FILE_DLL` | 0x2000 | File is a DLL |

### Optional Header

The Optional Header is actually required for executables and contains critical information:

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                     PE32+ Optional Header (x64)                             │
├─────────────────────────────────────────────────────────────────────────────┤
│  Offset  │  Size  │  Field                   │  Description                │
├──────────┼────────┼──────────────────────────┼─────────────────────────────┤
│          │        │  STANDARD FIELDS         │                             │
│  0x00    │  2     │  Magic                   │  0x20b for PE32+            │
│  0x02    │  1     │  MajorLinkerVersion      │                             │
│  0x03    │  1     │  MinorLinkerVersion      │                             │
│  0x04    │  4     │  SizeOfCode              │  Total code section size    │
│  0x08    │  4     │  SizeOfInitializedData   │  Total initialized data     │
│  0x0C    │  4     │  SizeOfUninitializedData │  Total BSS size             │
│  0x10    │  4     │  AddressOfEntryPoint     │  RVA of entry point         │
│  0x14    │  4     │  BaseOfCode              │  RVA of code section        │
│          │        │                          │                             │
│          │        │  WINDOWS-SPECIFIC FIELDS │                             │
│  0x18    │  8     │  ImageBase               │  Preferred load address     │
│  0x20    │  4     │  SectionAlignment        │  Alignment in memory (4KB)  │
│  0x24    │  4     │  FileAlignment           │  Alignment in file (512B)   │
│  ...     │  ...   │  OS/Version fields       │                             │
│  0x38    │  4     │  SizeOfImage             │  Total size in memory       │
│  0x3C    │  4     │  SizeOfHeaders           │  Size of all headers        │
│  ...     │  ...   │  Checksum, Subsystem     │                             │
│  0x58    │  8     │  SizeOfStackReserve      │  Stack reserve size         │
│  0x60    │  8     │  SizeOfStackCommit       │  Initial stack commit       │
│  0x68    │  8     │  SizeOfHeapReserve       │  Heap reserve size          │
│  0x70    │  8     │  SizeOfHeapCommit        │  Initial heap commit        │
│  ...     │  ...   │  LoaderFlags             │                             │
│  0x78    │  4     │  NumberOfRvaAndSizes     │  Number of data dirs (16)   │
│          │        │                          │                             │
│          │        │  DATA DIRECTORIES[16]    │  (each 8 bytes)            │
│  0x80    │  8     │  Export Table            │  RVA + Size                 │
│  0x88    │  8     │  Import Table            │  RVA + Size                 │
│  0x90    │  8     │  Resource Table          │  RVA + Size                 │
│  0x98    │  8     │  Exception Table         │  RVA + Size                 │
│  ...     │  ...   │  ... (12 more)           │  Certificate, Reloc, etc.   │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### Data Directories

| Index | Name | Description |
|-------|------|-------------|
| 0 | Export | Exported functions (mainly DLLs) |
| 1 | Import | Imported functions/APIs |
| 2 | Resource | Icons, strings, manifests |
| 5 | Base Reloc | Relocations for ASLR |
| 9 | TLS | Thread-local storage |
| 12 | IAT | Import Address Table |

---

### Section Headers

Sections in PE are analogous to PT_LOAD segments in ELF:

```c
typedef struct {
    char Name[8];               // Section name (null-padded)
    uint32_t VirtualSize;       // Size in memory
    uint32_t VirtualAddress;    // RVA in memory
    uint32_t SizeOfRawData;     // Size on disk
    uint32_t PointerToRawData;  // Offset on disk
    uint32_t PointerToRelocations;
    uint32_t PointerToLinenumbers;
    uint16_t NumberOfRelocations;
    uint16_t NumberOfLinenumbers;
    uint32_t Characteristics;   // Flags (permissions, type)
} t_pe_section_header;
```

#### Section Characteristics

| Flag | Value | Meaning |
|------|-------|---------|
| `IMAGE_SCN_CNT_CODE` | 0x00000020 | Contains code |
| `IMAGE_SCN_CNT_INITIALIZED_DATA` | 0x00000040 | Contains initialized data |
| `IMAGE_SCN_CNT_UNINITIALIZED_DATA` | 0x00000080 | Contains BSS |
| `IMAGE_SCN_MEM_SHARED` | 0x10000000 | Can be shared |
| `IMAGE_SCN_MEM_EXECUTE` | 0x20000000 | Executable |
| `IMAGE_SCN_MEM_READ` | 0x40000000 | Readable |
| `IMAGE_SCN_MEM_WRITE` | 0x80000000 | Writable |

#### Common Section Names

| Name | Purpose |
|------|---------|
| `.text` or `CODE` | Executable code |
| `.data` | Initialized data |
| `.rdata` | Read-only data |
| `.bss` | Uninitialized data |
| `.idata` | Import table |
| `.edata` | Export table |
| `.reloc` | Base relocations |
| `.rsrc` | Resources |
| `.tls` | Thread-local storage |

---

### PE Memory Layout

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                    Windows Process Memory Layout (x64)                      │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  0x7fff_ffff_ffff  ┌─────────────────────────────────────┐                 │
│        ↓           │         [Stack]                     │  1-8 MB typical │
│                    │         grows downward              │                 │
│                    │                                     │                 │
│        ↓           │                                     │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [User-Kernel Border]        │  0x7fff_ffff_0000│
│                    │         (System space above)        │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Memory Mapped Files]       │                 │
│                    │         DLLs, shared memory         │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Heap]                      │  Default heap │
│                    │         (Process heap)                │                 │
│                    │         Additional heaps →          │                 │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Thread Storage]            │  TEB, TLS       │
│                    ├─────────────────────────────────────┤                 │
│                    │         [PEB]                       │  Process Env    │
│                    ├─────────────────────────────────────┤                 │
│                    │         [Sections]                  │                 │
│   ImageBase        │  ┌────────┬────────┬────────┐        │  Loaded at      │
│   (typical         │  │ .text  │ .data  │  ...   │        │  ImageBase or   │
│    0x1400_0000)    │  │ (code) │ (data) │        │        │  relocated      │
│                    │  └────────┴────────┴────────┘        │                 │
│                    │                                     │                 │
│  0x0000_0000_0000  └─────────────────────────────────────┘  (64-bit)       │
│                                                                             │
│  0x0000_0000       [64KB reserved (NULL pointer protection)]              │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

#### PE vs ELF Key Differences

| Aspect | ELF | PE |
|--------|-----|-----|
| Header start | Offset 0 | DOS header at 0, PE at e_lfanew |
| Loadable units | PT_LOAD segments | Sections |
| Position independence | ET_DYN with vaddr=0 | DLL with relocations |
| Preferred base | Implicit from vaddr | Explicit ImageBase field |
| Relocations | .rela.dyn, .rela.plt | .reloc section |
| Import binding | PLT/GOT | IAT (Import Address Table) |
| Stack/Heap sizing | Runtime via brk/mmap | Static in OptionalHeader |

---

## Woody Woodpacker Architecture

### Overview

Woody Woodpacker is a binary packer that encrypts and compresses executables while maintaining their ability to run. It uses a **three-stage loading architecture** to solve the brk problem.

### Three-Stage Architecture

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         PACKED EXECUTABLE STRUCTURE                         │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  FILE LAYOUT:                                                               │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  ELF Header (new)                                                   │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  Program Headers (for packed exe)                                     │   │
│  │  - PHDR segment (itself)                                             │   │
│  │  - Stage1 segments (loader code)                                     │   │
│  │  - [BRK extension if needed]                                         │   │
│  │  - GNU_STACK                                                         │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  [PADDING]                                                           │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  Stage1 (loader) ───────────────────┐                                │   │
│  │  - PIE executable                   │                                │   │
│  │  - Reads /proc/self/exe             │                                │   │
│  │  - Loads stage2 into memory         │                                │   │
│  │  - Jumps to stage2                  │                                │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  Stage2 (runtime loader) ───────────┐                                │   │
│  │  - PIE executable                   │                                │   │
│  │  - Decrypts guest                   │                                │   │
│  │  - Loads interpreter (ld-linux)   │                                │   │
│  │  - Loads guest                      │                                │   │
│  │  - Applies relocations              │                                │   │
│  │  - Fixes auxv for guest             │                                │   │
│  │  - Transfers control to guest     │                                │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  Guest (encrypted/compressed)                                       │   │
│  │  - Original binary contents                                          │   │
│  ├─────────────────────────────────────────────────────────────────────┤   │
│  │  Manifest (footer with metadata)                                    │   │
│  │  - Magic number                                                      │   │
│  │  - Stage2 location                                                   │   │
│  │  - Guest location                                                    │   │
│  │  - Encryption parameters                                             │   │
│  │  - Original entry point                                              │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### Stage-by-Stage Flow

```
KERNEL LOADS PACKED EXE
         │
         ▼
┌─────────────────────────────────────┐
│   Stage1 Execution                  │
│   - Inherits packed exe's memory    │
│   - Shares packed exe's brk         │
│   - Maps at fixed addresses         │
│                                     │
│   Actions:                          │
│   1. Open /proc/self/exe            │
│   2. Find manifest at EOF           │
│   3. Read stage2 from file          │
│   4. loader_parse_elf(stage2)       │
│   5. loader_load_segments(stage2) │ ← mmap(NULL) "out of the way"
│   6. Apply relocations              │
│   7. Jump to stage2                 │
└──────────────┬──────────────────────┘
               │
               ▼
┌─────────────────────────────────────┐
│   Stage2 Execution                  │
│   - Loaded at kernel-chosen address │
│   - NOT in packed exe's hull        │
│   - Free to use any addresses       │
│                                     │
│   Actions:                          │
│   1. Decrypt guest                  │
│   2. Parse guest ELF                │
│   3. Load ld-linux.so (if needed) │
│   4. Load guest at correct address  │ ← MAP_FIXED, uses correct hull
│   5. Fix auxv (AT_ENTRY, AT_PHDR)   │
│   6. Jump to ld-linux or guest      │
└──────────────┬──────────────────────┘
               │
               ▼
┌─────────────────────────────────────┐
│   Guest Execution                   │
│   - Loaded at original addresses    │
│   - Correct brk from packed exe     │
│   - Original auxv values            │
│   - Runs as if never packed!        │
└─────────────────────────────────────┘
```

### Why Three Stages?

The key insight is the **brk problem**:

1. **Stage1** must be loaded at the **guest's fixed addresses** (so the guest can run there later)
2. Stage1 therefore **inherits the packed exe's brk position** (which matches the guest's brk)
3. If Stage1 tried to load the guest directly, it would conflict with itself in memory
4. **Stage2** is loaded separately via `mmap(NULL)` at a **kernel-chosen address** "out of the way"
5. Stage2 then has free reign to `mmap` the guest at its correct addresses using `MAP_FIXED`

This separation is necessary because:
- `PT_LOAD` segments in the packed executable are mapped by the kernel loader
- Those segments must cover the guest's address range (to set brk correctly)
- But the guest data isn't there yet (it's encrypted in the file)
- Stage2 bridges this gap by loading after the kernel loader is done

---

## Quick Reference Tables

### ELF Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `ELFMAG` | `\x7fELF` | Magic bytes |
| `ELFCLASS64` | 2 | 64-bit class |
| `ELFDATA2LSB` | 1 | Little-endian |
| `ET_EXEC` | 2 | Executable type |
| `ET_DYN` | 3 | Dynamic/PIE type |
| `EM_X86_64` | 62 | x86-64 machine |
| `PT_LOAD` | 1 | Loadable segment |
| `PT_DYNAMIC` | 2 | Dynamic segment |
| `PF_X` | 1 | Execute permission |
| `PF_W` | 2 | Write permission |
| `PF_R` | 4 | Read permission |

### PE Constants

| Constant | Value | Description |
|----------|-------|-------------|
| `IMAGE_DOS_SIGNATURE` | 0x5A4D | "MZ" |
| `IMAGE_NT_SIGNATURE` | 0x00004550 | "PE\0\0" |
| `IMAGE_FILE_MACHINE_AMD64` | 0x8664 | x64 machine |
| `IMAGE_FILE_EXECUTABLE_IMAGE` | 0x0002 | Executable flag |
| `IMAGE_FILE_DLL` | 0x2000 | DLL flag |
| `IMAGE_SCN_MEM_EXECUTE` | 0x20000000 | Execute permission |
| `IMAGE_SCN_MEM_READ` | 0x40000000 | Read permission |
| `IMAGE_SCN_MEM_WRITE` | 0x80000000 | Write permission |
| `IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE` | 0x0040 | ASLR enabled |
| `IMAGE_DLLCHARACTERISTICS_NX_COMPAT` | 0x0100 | DEP/NX enabled |

### Syscalls Reference (x86_64 Linux)

| Number | Name | Purpose |
|--------|------|---------|
| 0 | `read` | Read from fd |
| 1 | `write` | Write to fd |
| 2 | `open` | Open file |
| 3 | `close` | Close fd |
| 9 | `mmap` | Map memory |
| 10 | `mprotect` | Change protection |
| 11 | `munmap` | Unmap memory |
| 12 | `brk` | Set program break |

---

## Further Reading

### Specifications

- [ELF Format Specification (TIS Committee)](http://www.sco.com/developers/gabi/latest/contents.html)
- [Microsoft PE and COFF Specification](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)
- [System V ABI (x86-64)](https://refspecs.linuxbase.org/elf/x86_64-abi-0.99.pdf)

### Tools for Analysis

```bash
# ELF analysis
readelf -a binary          # All information
readelf -l binary          # Program headers
readelf -S binary          # Section headers
objdump -d binary          # Disassembly

# PE analysis (Linux)
pefile binary              # Python pefile module
objdump -x binary          # Headers

# Runtime analysis
cat /proc/self/maps        # View memory maps
strace -e mmap,mprotect,mmap2 ./binary  # Trace memory operations
```
