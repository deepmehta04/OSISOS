
# OSISOS

**An experimental standalone x86 operating system kernel built from scratch in C and Assembly.**

OSISOS is an educational operating system project targeting 32-bit x86 systems. It explores the internals of kernel development, hardware interaction, memory management, multitasking, storage, and networking without relying on a host operating system at runtime.

The kernel is designed to run in a constrained QEMU environment with a 32 MB memory configuration.

## Architecture

- **Architecture:** i686 / 32-bit x86
- **Boot protocol:** Multiboot1
- **Languages:** C, x86 Assembly
- **Compiler:** GCC
- **Emulator:** QEMU
- **Build system:** GNU Make
- **Bootloader:** GRUB

## Implemented Subsystems

### Boot and CPU Initialization
- Multiboot1 kernel entry
- GDT initialization
- IDT and exception handling
- PIC configuration
- Interrupt handling
- Kernel entry and initialization

### Memory Management
- Physical memory management using a bitmap allocator
- 4 KB paging
- Identity-mapped initial memory region
- Kernel heap allocation
- Page mapping utilities
- Null-page protection

### Tasking and User Mode
- Task control blocks
- Task creation and cooperative yielding
- Context-switch assembly routines
- TSS kernel-stack configuration
- Ring 3 transition
- System-call interface

**Current limitation:** Tasks currently share the kernel page directory. Independent per-process address-space isolation should not be assumed.

### Storage and Filesystem
- IDE disk access
- Custom OSISOS filesystem (OFS)
- Inode-based metadata
- File allocation and filesystem migration logic
- Shell filesystem commands

### Networking
- PCI device discovery
- Intel E1000 network driver
- Ethernet and network-layer implementation
- TCP and UDP
- DHCP and DNS
- HTTP server and network services

The networking stack is experimental and should not be considered a complete standards-compliant implementation.

### Kernel Utilities
- VGA text terminal
- Keyboard input
- Shell
- Kernel logging
- Panic and exception reporting
- Authentication utilities
- SHA-256 implementation

## Project Structure

```text
OSISOS/
├── kernel/
│   ├── arch/i386/     # Boot, GDT, IDT, context switching
│   ├── core/          # Kernel, shell, tasks, syscalls
│   ├── drivers/       # IDE, PCI, E1000, keyboard, timer
│   ├── fs/            # OFS filesystem
│   ├── mm/            # Physical and virtual memory
│   ├── net/           # TCP, UDP, DHCP, DNS, HTTP
│   ├── include/
│   ├── isodir/
│   ├── Makefile
│   └── linker.ld
├── docs/
├── tools/
├── wasm/
├── ARCHITECTURE.md
└── README.md
```

## Building

### Requirements

- GCC with 32-bit compilation support
- GNU Make
- GRUB utilities (`grub-mkrescue`)
- xorriso
- QEMU (`qemu-system-i386`)
- `qemu-img`

On a Debian/Ubuntu-based system, install the required toolchain and emulator packages before building.

### Build the kernel

```bash
cd kernel
make
```

### Generate a bootable ISO

```bash
make iso
```

### Run in QEMU

```bash
make run
```

The default QEMU target uses a 32 MB memory configuration and an emulated Intel E1000 network adapter.

### Run without the ISO boot flow

```bash
make run-direct
```

## Networking Experiments

The Makefile also provides networking configurations for experimentation:

```bash
make run-socket
make run-socket2
```

These targets are intended for connecting two QEMU instances through a socket-backed network device.

## Engineering Goals

OSISOS is an ongoing systems programming project focused on understanding:

- CPU privilege levels
- Interrupts and context switching
- Physical and virtual memory
- Kernel/user-space boundaries
- Device drivers
- Filesystem implementation
- Network protocol implementation
- Low-level debugging

## Current Limitations

- The initial target is 32-bit x86.
- Tasking is experimental and currently uses a shared page directory.
- Independent process memory isolation is not implemented.
- Networking protocols have incomplete standards coverage.
- Hardware support is limited to the implemented drivers.
- The filesystem is a custom experimental implementation.

## Future Work

- Independent address spaces and process isolation
- Preemptive scheduling
- More robust memory allocation
- Filesystem reliability and recovery
- Improved networking and protocol testing
- Additional hardware drivers
- Kernel debugging and diagnostics

## License

See the repository license information.
