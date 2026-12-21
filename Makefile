CC ?= gcc
LD ?= ld
GRUB_MKRESCUE ?= grub-mkrescue
RUSTC ?= rustc
CFLAGS = -m64 -mcmodel=large -mno-red-zone -mgeneral-regs-only -fno-pie -fno-pic -fno-stack-protector -fno-builtin -fno-asynchronous-unwind-tables -ffreestanding -Wall -Wextra -Werror -O2 -Ikernel/include
BUILD = build$(if $(filter 1,$(RUST_ABI)),/rust)$(if $(filter 1,$(PIT_PROBE)),/pit)
OBJS = $(BUILD)/boot.o $(BUILD)/kernel.o $(BUILD)/boot_memory.o $(BUILD)/cpu_x86.o $(BUILD)/frame_pool.o $(BUILD)/frame_pool_boot.o $(BUILD)/scheduler.o $(BUILD)/serial.o $(BUILD)/interrupts.o $(BUILD)/idt_gate.o $(BUILD)/interrupt_stubs.o

ifeq ($(RUST_ABI),1)
OBJS += $(BUILD)/rust_abi_probe.o
RUST_PROBE_CFLAGS := -DGENESIS_RUST_ABI=1
RUST_SMOKE_FLAGS := --expect-rust-abi
endif

ifeq ($(PIT_PROBE),1)
OBJS += $(BUILD)/pit_probe.o
PIT_PROBE_CFLAGS := -DGENESIS_PIT_PROBE=1
PIT_SMOKE_FLAGS := --expect-timer
endif

.PHONY: all check test iso run smoke smoke-matrix smoke-cpus smoke-unsupported-cpu smoke-rust smoke-pit smoke-footprint clean
all: $(BUILD)/genesis.elf
$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/boot.o: boot/x86_64/boot.S | $(BUILD)
	$(CC) -m64 -c -o $@ $<
$(BUILD)/kernel.o: kernel/src/kernel.c kernel/include/scheduler.h kernel/include/idt.h kernel/include/serial.h kernel/include/boot_memory.h kernel/include/cpu_x86.h kernel/include/frame_pool.h kernel/include/pit_probe.h | $(BUILD)
	$(CC) $(CFLAGS) $(RUST_PROBE_CFLAGS) $(PIT_PROBE_CFLAGS) -c -o $@ $<
$(BUILD)/rust_abi_probe.o: experiments/rust-abi/probe.rs | $(BUILD)
	$(RUSTC) --edition=2021 --target x86_64-unknown-none --crate-type=lib --emit=obj -C panic=abort -C relocation-model=static -C opt-level=2 -o $@ $<
$(BUILD)/boot_memory.o: kernel/src/boot_memory.c kernel/include/boot_memory.h kernel/include/frame_pool.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/cpu_x86.o: kernel/src/cpu_x86.c kernel/include/cpu_x86.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/frame_pool.o: kernel/src/frame_pool.c kernel/include/frame_pool.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/frame_pool_boot.o: kernel/src/frame_pool_boot.c kernel/include/frame_pool.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/scheduler.o: kernel/src/scheduler.c kernel/include/scheduler.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/serial.o: kernel/src/serial.c kernel/include/serial.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/pit_probe.o: kernel/src/pit_probe.c kernel/include/pit_probe.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/interrupt_stubs.o: kernel/arch/x86_64/interrupt_stubs.S | $(BUILD)
	$(CC) $(PIT_PROBE_CFLAGS) -m64 -c -o $@ $<
$(BUILD)/interrupts.o: kernel/src/interrupts.c kernel/include/idt.h kernel/include/serial.h kernel/include/pit_probe.h | $(BUILD)
	$(CC) $(CFLAGS) $(PIT_PROBE_CFLAGS) -c -o $@ $<
$(BUILD)/idt_gate.o: kernel/src/idt_gate.c kernel/include/idt.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<
$(BUILD)/genesis.elf: $(OBJS) linker.ld
	$(LD) -m elf_x86_64 -z max-page-size=0x1000 -T linker.ld -o $@ $(OBJS)
check: all test
	python3 tools/check_multiboot.py $(BUILD)/genesis.elf
	GENESIS_TEST_ELF="$(BUILD)/genesis.elf" python3 -m unittest discover -s tests -p "test_*.py" -v
test: | $(BUILD)
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_scheduler.c kernel/src/scheduler.c -o $(BUILD)/test_scheduler
	./$(BUILD)/test_scheduler
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_idt_gate.c kernel/src/idt_gate.c -o $(BUILD)/test_idt_gate
	./$(BUILD)/test_idt_gate
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_trap_frame.c -o $(BUILD)/test_trap_frame
	./$(BUILD)/test_trap_frame
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_boot_memory.c kernel/src/boot_memory.c -o $(BUILD)/test_boot_memory
	./$(BUILD)/test_boot_memory
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_boot_metadata.c kernel/src/boot_memory.c -o $(BUILD)/test_boot_metadata
	./$(BUILD)/test_boot_metadata
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_frame_pool.c kernel/src/frame_pool.c -o $(BUILD)/test_frame_pool
	./$(BUILD)/test_frame_pool
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_boot_arena.c kernel/src/boot_memory.c kernel/src/frame_pool.c -o $(BUILD)/test_boot_arena
	./$(BUILD)/test_boot_arena
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_cpu_x86.c kernel/src/cpu_x86.c -o $(BUILD)/test_cpu_x86
	./$(BUILD)/test_cpu_x86
iso: $(BUILD)/genesis.iso
$(BUILD)/genesis.iso: $(BUILD)/genesis.elf boot/grub/grub.cfg
	mkdir -p $(BUILD)/iso-root/boot/grub
	cp $(BUILD)/genesis.elf $(BUILD)/iso-root/boot/genesis.elf
	cp boot/grub/grub.cfg $(BUILD)/iso-root/boot/grub/grub.cfg
	$(GRUB_MKRESCUE) -o $@ $(BUILD)/iso-root
smoke: iso
	python3 tools/qemu_smoke.py $(BUILD)/genesis.iso $(RUST_SMOKE_FLAGS) $(PIT_SMOKE_FLAGS)
smoke-rust:
	$(MAKE) BUILD=build/rust RUST_ABI=1 check smoke
smoke-footprint: iso
	python3 -m tools.qemu_footprint $(BUILD)/genesis.elf $(BUILD)/genesis.iso
smoke-pit:
	$(MAKE) PIT_PROBE=1 check smoke-matrix smoke-cpus
smoke-matrix: iso
	@set -e; for mem in 128 256 512; do echo "QEMU: $$mem MiB"; python3 tools/qemu_smoke.py $(BUILD)/genesis.iso --memory-mib $$mem $(RUST_SMOKE_FLAGS) $(PIT_SMOKE_FLAGS); done
smoke-cpus: iso
	@set -e; for cpu in qemu64 core2duo; do echo "QEMU CPU: $$cpu"; python3 tools/qemu_smoke.py $(BUILD)/genesis.iso --cpu $$cpu $(RUST_SMOKE_FLAGS) $(PIT_SMOKE_FLAGS); done
smoke-unsupported-cpu: iso
	python3 tools/qemu_unsupported_cpu.py $(BUILD)/genesis.iso
run: iso
	qemu-system-x86_64 -machine accel=tcg -boot d -cdrom $(BUILD)/genesis.iso -m 256M -display none -serial stdio -monitor none -no-reboot
clean:
	rm -rf $(BUILD)

# Host-side diagnostics bridge; not linked into the boot image.
.PHONY: test-desktop-bridge
test-desktop-bridge: | $(BUILD)
	$(CC) -Wall -Wextra -Werror -std=c11 -Ikernel/include tests/test_scheduler_snapshot.c kernel/src/scheduler_snapshot.c kernel/src/scheduler.c -o $(BUILD)/test_scheduler_snapshot
	./$(BUILD)/test_scheduler_snapshot
	$(CC) $(CFLAGS) -c kernel/src/scheduler_snapshot.c -o $(BUILD)/scheduler_snapshot.o

# Host-only planner, not linked into the boot image.
.PHONY: test-memory-plan
test-memory-plan: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/memory_plan.c tests/test_memory_plan.c -o $(BUILD)/test_memory_plan
	./$(BUILD)/test_memory_plan
	$(CC) -std=c11 -Wall -Wextra -Werror -ffreestanding -fno-builtin -O2 -Ikernel/include -c kernel/src/memory_plan.c -o $(BUILD)/memory_plan.o
	$(CC) -shared -fPIC -O2 -Ikernel/include kernel/src/memory_plan.c -o $(BUILD)/memory_plan.so
	python3 tests/memory_plan_oracle.py ./$(BUILD)/memory_plan.so

# Host-only Multiboot map inventory; no physical memory access.
.PHONY: test-memory-inventory
test-memory-inventory: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/memory_plan.c kernel/src/memory_inventory.c tests/test_memory_inventory.c -o $(BUILD)/test_memory_inventory
	./$(BUILD)/test_memory_inventory
	$(CC) $(CFLAGS) -c kernel/src/memory_inventory.c -o $(BUILD)/memory_inventory.o

# Host-only boot metadata reservation inventory, not linked into the kernel.
.PHONY: test-boot-reservations
test-boot-reservations: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/boot_reservations.c kernel/src/framebuffer_reservation.c kernel/src/memory_inventory.c kernel/src/memory_plan.c tests/test_boot_reservations.c -o $(BUILD)/test_boot_reservations
	./$(BUILD)/test_boot_reservations
	$(CC) $(CFLAGS) -c kernel/src/boot_reservations.c -o $(BUILD)/boot_reservations.o

.PHONY: test-boot-modules
test-boot-modules: test-boot-reservations
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/boot_reservations.c kernel/src/framebuffer_reservation.c kernel/src/memory_inventory.c kernel/src/memory_plan.c tests/test_boot_modules.c -o $(BUILD)/test_boot_modules
	./$(BUILD)/test_boot_modules

.PHONY: test-boot-framebuffer
test-boot-framebuffer: test-boot-modules
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/framebuffer_reservation.c tests/test_framebuffer_reservation.c -o $(BUILD)/test_framebuffer_reservation
	./$(BUILD)/test_framebuffer_reservation
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/boot_reservations.c kernel/src/framebuffer_reservation.c kernel/src/memory_inventory.c kernel/src/memory_plan.c tests/test_boot_framebuffer.c -o $(BUILD)/test_boot_framebuffer
	./$(BUILD)/test_boot_framebuffer
	$(CC) $(CFLAGS) -c kernel/src/framebuffer_reservation.c -o $(BUILD)/framebuffer_reservation.o

.PHONY: test-page-leases
test-page-leases: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/page_leases.c tests/test_page_leases.c -o $(BUILD)/test_page_leases
	./$(BUILD)/test_page_leases
	$(CC) $(CFLAGS) -c kernel/src/page_leases.c -o $(BUILD)/page_leases.o

.PHONY: test-page-lifecycle
test-page-lifecycle: test-page-leases test-boot-framebuffer
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/page_leases.c kernel/src/boot_reservations.c kernel/src/memory_inventory.c kernel/src/memory_plan.c kernel/src/framebuffer_reservation.c tests/test_page_lifecycle.c -o $(BUILD)/test_page_lifecycle
	./$(BUILD)/test_page_lifecycle

.PHONY: test-page-arena
test-page-arena: test-page-leases
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/page_arena.c kernel/src/page_leases.c tests/test_page_arena.c -o $(BUILD)/test_page_arena
	./$(BUILD)/test_page_arena
	$(CC) $(CFLAGS) -c kernel/src/page_arena.c -o $(BUILD)/page_arena.o

.PHONY: test-page-arena-sync
test-page-arena-sync: test-page-arena
	$(CC) -std=c11 -Wall -Wextra -Werror -pthread -Ikernel/include kernel/src/page_arena_sync.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_page_arena_sync.c -o $(BUILD)/test_page_arena_sync
	timeout 30 ./$(BUILD)/test_page_arena_sync
	$(CC) $(CFLAGS) -c kernel/src/page_arena_sync.c -o $(BUILD)/page_arena_sync.o

.PHONY: test-vm-model
test-vm-model: test-page-arena-sync
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/vm_model.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_vm_model.c -o $(BUILD)/test_vm_model
	./$(BUILD)/test_vm_model
	$(CC) $(CFLAGS) -c kernel/src/vm_model.c -o $(BUILD)/vm_model.o

.PHONY: test-vm-sync
test-vm-sync: test-vm-model
	$(CC) -std=c11 -Wall -Wextra -Werror -pthread -Ikernel/include kernel/src/vm_sync.c kernel/src/vm_model.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_vm_sync.c -o $(BUILD)/test_vm_sync
	timeout 30 ./$(BUILD)/test_vm_sync
	$(CC) $(CFLAGS) -c kernel/src/vm_sync.c -o $(BUILD)/vm_sync.o

.PHONY: test-vm-lifecycle-sync
test-vm-lifecycle-sync: test-vm-sync
	$(CC) -std=c11 -Wall -Wextra -Werror -pthread -Ikernel/include kernel/src/vm_sync.c kernel/src/vm_model.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_vm_lifecycle_sync.c -o $(BUILD)/test_vm_lifecycle_sync
	timeout 30 ./$(BUILD)/test_vm_lifecycle_sync

.PHONY: test-paging-codec
test-paging-codec: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paging_codec.c tests/test_paging_codec.c -o $(BUILD)/test_paging_codec
	./$(BUILD)/test_paging_codec
	$(CC) $(CFLAGS) -c kernel/src/paging_codec.c -o $(BUILD)/paging_codec.o

.PHONY: test-paging-tree
test-paging-tree: test-paging-codec
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paging_tree.c kernel/src/paging_codec.c tests/test_paging_tree.c -o $(BUILD)/test_paging_tree
	./$(BUILD)/test_paging_tree
	$(CC) $(CFLAGS) -c kernel/src/paging_tree.c -o $(BUILD)/paging_tree.o

.PHONY: test-paged-arena
test-paged-arena: test-paging-tree test-page-arena
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paged_arena.c kernel/src/paging_tree.c kernel/src/paging_codec.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_paged_arena.c -o $(BUILD)/test_paged_arena
	./$(BUILD)/test_paged_arena
	$(CC) $(CFLAGS) -c kernel/src/paged_arena.c -o $(BUILD)/paged_arena.o

.PHONY: test-paged-spaces
test-paged-spaces: test-paged-arena test-paging-pool
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paged_spaces.c kernel/src/paging_pool.c kernel/src/paging_codec.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_paged_spaces.c -o $(BUILD)/test_paged_spaces
	./$(BUILD)/test_paged_spaces
	$(CC) $(CFLAGS) -c kernel/src/paged_spaces.c -o $(BUILD)/paged_spaces.o

.PHONY: test-paging-pool
test-paging-pool: test-paging-codec
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paging_pool.c kernel/src/paging_codec.c tests/test_paging_pool.c -o $(BUILD)/test_paging_pool
	./$(BUILD)/test_paging_pool
	$(CC) $(CFLAGS) -c kernel/src/paging_pool.c -o $(BUILD)/paging_pool.o

.PHONY: test-paging-caps
test-paging-caps: | $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paging_caps.c tests/test_paging_caps.c -o $(BUILD)/test_paging_caps
	./$(BUILD)/test_paging_caps
	$(CC) $(CFLAGS) -c kernel/src/paging_caps.c -o $(BUILD)/paging_caps.o

.PHONY: test-paging-image
test-paging-image: test-paging-pool
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paging_image.c kernel/src/paging_codec.c tests/test_paging_image.c -o $(BUILD)/test_paging_image
	./$(BUILD)/test_paging_image
	$(CC) $(CFLAGS) -c kernel/src/paging_image.c -o $(BUILD)/paging_image.o

.PHONY: test-paged-snapshot
test-paged-snapshot: test-paged-spaces test-paging-image
	$(CC) -std=c11 -Wall -Wextra -Werror -Ikernel/include kernel/src/paged_snapshot.c kernel/src/paged_spaces.c kernel/src/paging_pool.c kernel/src/paging_codec.c kernel/src/paging_image.c kernel/src/page_arena.c kernel/src/page_leases.c tests/test_paged_snapshot.c -o $(BUILD)/test_paged_snapshot
	./$(BUILD)/test_paged_snapshot
	$(CC) $(CFLAGS) -c kernel/src/paged_snapshot.c -o $(BUILD)/paged_snapshot.o
