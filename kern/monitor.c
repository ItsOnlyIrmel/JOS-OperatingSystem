// Simple command-line kernel monitor useful for
// controlling the kernel and exploring the system interactively.

#include <inc/assert.h>
#include <inc/memlayout.h>
#include <inc/stdio.h>
#include <inc/string.h>
#include <inc/x86.h>

#include <kern/console.h>
#include <kern/kdebug.h>
#include <kern/trap.h>
#include <kern/monitor.h>
#include <kern/pmap.h>

#define CMDBUF_SIZE 80 // enough for one VGA text line

struct Command {
  const char *name;
  const char *desc;
  // return -1 to force monitor to exit
  int (*func)(int argc, char **argv, struct Trapframe *tf);
};

int showmappings(int, char **, struct Trapframe *);
int set_pm(int, char **, struct Trapframe *);
static struct Command commands[] = {
    {"help", "Display this list of commands", mon_help},
    {"kerninfo", "Display information about the kernel", mon_kerninfo},
    {"backtrace", "Display stack backtrace", mon_backtrace},
    {"p_backtrace", "Display previous backtrace", p_backtrace},
    {"showmappings", "Show mapped pages permisions", showmappings},
    {"setpm", "Sets permissions of selected pages", set_pm}};

/***** Implementations of basic kernel monitor commands *****/

int mon_help(int argc, char **argv, struct Trapframe *tf) {
  int i;

  for (i = 0; i < ARRAY_SIZE(commands); i++)
    cprintf("%s - %s\n", commands[i].name, commands[i].desc);
  return 0;
}

int mon_kerninfo(int argc, char **argv, struct Trapframe *tf) {
  extern char _start[], entry[], etext[], edata[], end[];

  cprintf("Special kernel symbols:\n");
  cprintf("  _start                  %08x (phys)\n", _start);
  cprintf("  entry  %08x (virt)  %08x (phys)\n", entry, entry - KERNBASE);
  cprintf("  etext  %08x (virt)  %08x (phys)\n", etext, etext - KERNBASE);
  cprintf("  edata  %08x (virt)  %08x (phys)\n", edata, edata - KERNBASE);
  cprintf("  end    %08x (virt)  %08x (phys)\n", end, end - KERNBASE);
  cprintf("Kernel executable memory footprint: %dKB\n",
          ROUNDUP(end - entry, 1024) / 1024);
  return 0;
}

int mon_backtrace(int argc, char **argv, struct Trapframe *tf) {
  uint32_t *ebp = (uint32_t *)read_ebp();
  cprintf("Stack backtrace:\n");
  while (ebp) {
    cprintf("ebp %x  eip %x  args", ebp, *(ebp + 1));
    cprintf(" %x", *(ebp + 2));
    cprintf(" %x", *(ebp + 3));
    cprintf(" %x", *(ebp + 4));
    cprintf(" %x", *(ebp + 5));
    cprintf(" %x\n", *(ebp + 6));
    ebp = (uint32_t *)*ebp;
  }
  return 0;
}

int p_backtrace(int argc, char **argv, struct Trapframe *tf) {
  uint32_t *ebp = (uint32_t *)read_ebp();
  cprintf("Stack backtrace:\n");
  while (ebp) {
    uint32_t eip = ebp[1];
    cprintf("ebp %x  eip %x  args", ebp, eip);
    int i;
    for (i = 2; i <= 6; ++i)
      cprintf(" %08.x", ebp[i]);
    cprintf("\n");
    struct Eipdebuginfo info;
    debuginfo_eip(eip, &info);
    cprintf("\t%s:%d: %.*s+%d\n", info.eip_file, info.eip_line,
            info.eip_fn_namelen, info.eip_fn_name, eip - info.eip_fn_addr);
    ebp = (uint32_t *)*ebp;
  }
  return 0;
}

/***** Kernel monitor command interpreter *****/

#define WHITESPACE "\t\r\n "
#define MAXARGS 16

static int runcmd(char *buf, struct Trapframe *tf) {
  int argc;
  char *argv[MAXARGS];
  int i;

  // Parse the command buffer into whitespace-separated arguments
  argc = 0;
  argv[argc] = 0;
  while (1) {
    // gobble whitespace
    while (*buf && strchr(WHITESPACE, *buf))
      *buf++ = 0;
    if (*buf == 0)
      break;

    // save and scan past next arg
    if (argc == MAXARGS - 1) {
      cprintf("Too many arguments (max %d)\n", MAXARGS);
      return 0;
    }
    argv[argc++] = buf;
    while (*buf && !strchr(WHITESPACE, *buf))
      buf++;
  }
  argv[argc] = 0;

  // Lookup and invoke the command
  if (argc == 0)
    return 0;
  for (i = 0; i < ARRAY_SIZE(commands); i++) {
    if (strcmp(argv[0], commands[i].name) == 0)
      return commands[i].func(argc, argv, tf);
  }
  cprintf("Unknown command '%s'\n", argv[0]);
  return 0;
}

void monitor(struct Trapframe *tf) {
  char *buf;

  cprintf("\nWelcome to the %kJOS%k kernel monitor!\n", 0x0200, 0x0700);
  cprintf("--------------------------------------------\n");
  int x = 1, y = 3, z = 4;
  cprintf("x %d, y %x, z %d\n", x, y, z);
  unsigned int i = 0x00646c72;
  cprintf("H%x Wo%s\n", 57616, &i);
  cprintf("x=%d y=%d\n", 3);
  cprintf("--------------------------------------------\n");
  cprintf("Type '%khelp%k' for a list of commands.\n", 0x0400, 0x0700);
  if (tf != NULL)
		print_trapframe(tf);
while (1) {
    buf = readline("K> ");
    if (buf != NULL)
      if (runcmd(buf, tf) < 0)
        break;
  }
}

uint32_t hex_to_int(char *c) {
  uint32_t ret = 0;
  c += 2; // To skip '0x' in hex number
  while (*c) {
    if (*c >= 'a')
      *c = *c - 'a' + '0' + 10; // convert hex [a,f] to [10, 15].
    ret = (ret << 4) + *c -
          '0'; // Converting string to  int using ASCII representations
               // (shifting left so I can add new 4 numbers).

    ++c;
  }
  return ret;
}

void print_pte(pte_t *pte) {
  cprintf("PTE_P: %x, PTE_U: %x, PTE_W: %x\n", *pte & PTE_P, *pte & PTE_U,
          *pte & PTE_W);
}

int showmappings(int command, char **addresses, struct Trapframe *tf) {
  if (command == 1) {
    cprintf("How to use: showmappings 0xbegin_addr 0xend_addr\n");
    return 0;
  }
  uint32_t begin = hex_to_int(addresses[1]);
  uint32_t end = hex_to_int(addresses[2]);
  for (; begin <= end; begin += PGSIZE) { // Iterating from begin to end address
    pte_t *pte = pgdir_walk(kern_pgdir, (void *)begin, 1);
    if (!pte)
      panic("Out of memory, caused by boot_map_region");
    if (*pte & PTE_P) {
      cprintf("Page %x: ", begin);
      print_pte(pte);
    } else
      cprintf("Page %x does not exist\n", begin);
  }
  return 0;
}

int set_pm(int command, char **addresses, struct Trapframe *tf) {
  if (command == 1) {
    cprintf("How to use: setpm 0xaddr [1 for set, 0 for clear] [P|U|W]\n");
    return 0;
  }
  uint32_t addr = hex_to_int(addresses[1]);
  pte_t *pte = pgdir_walk(kern_pgdir, (void *)addr, 1);
  uint32_t perm = 0;
  if (addresses[3][0] == 'P')
    perm = PTE_P;
  if (addresses[3][0] == 'U')
    perm = PTE_U;
  if (addresses[3][0] == 'W')
    perm = PTE_W;             // set perm that will be applied to pte
  if (addresses[2][0] == '0') // reset permissions
    *pte = *pte & ~perm;
  else
    *pte = *pte | perm;
  cprintf("Page %x: ", addr);
  print_pte(pte);
  return 0;
}
// Detailed explanation of the 4 functions above is in answers_2.txt
