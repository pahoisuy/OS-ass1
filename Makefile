#
# kernel/Makefile
#

# Toi da them 'buddy.c' vao danh sach nay cho ban:
KSRCS = \
	entry.S \
	start.c \
	console.c \
	printf.c \
	uart.c \
	kalloc.c \
	buddy.c \
	spinlock.c \
	string.c \
	main.c \
	vm.c \
	proc.c \
	swtch.S \
	trampoline.S \
	trap.c \
	syscall.c \
	sysproc.c \
	bio.c \
	fs.c \
	log.c \
	sleeplock.c \
	file.c \
	pipe.c \
	exec.c \
	sysfile.c \
	kernelvec.S \
	plic.c \
	virtio_disk.c

KOBJS = $(patsubst %.c, %.o, $(filter %.c, $(KSRCS))) \
	$(patsubst %.S, %.o, $(filter %.S, $(KSRCS)))

OBJS = $(KOBJS)

all: kernel/kernel

# Linker rule
kernel/kernel: $(KOBJS) kernel/kernel.ld
	$(LD) $(LDFLAGS) -T kernel/kernel.ld -o kernel/kernel $(KOBJS)
	$(OBJDUMP) -S kernel/kernel > kernel/kernel.asm
	$(OBJDUMP) -t kernel/kernel | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > kernel/kernel.sym

# Compiler rules
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

%.o: %.S
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f *.o kernel/kernel kernel/kernel.asm kernel/kernel.sym

include ../user/user.mk
