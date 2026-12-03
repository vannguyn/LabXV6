#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "sysinfo.h"
#include "ptree.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  exit(n);
  return 0;  // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return fork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return wait(p);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int n;

  argint(0, &n);
  addr = myproc()->sz;
  if(growproc(n) < 0)
    return -1;
  return addr;
}

uint64
sys_sleep(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if(n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while(ticks - ticks0 < n){
    if(killed(myproc())){
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64
sys_trace(void)
{
  int mask;

  argint(0, &mask);
  myproc()->trace_mask = mask;
  return 0;
}

uint64
sys_sysinfo(void)
{
  uint64 uaddr;
  struct sysinfo info;
  struct proc *p = myproc();

  argaddr(0, &uaddr);

  info.freemem = kmem_freemem();
  info.nproc = proc_nproc();

  if(copyout(p->pagetable, uaddr, (char *)&info, sizeof(info)) < 0)
    return -1;
  return 0;
}

uint64
sys_ptree(void)
{
  uint64 addr;  // user pointer to ptreeinfo array
  int max;

  argaddr(0, &addr);
  argint(1, &max);

  // Validate arguments
  if(addr == 0 || max <= 0)
    return -1;

  // Use a kernel buffer to collect process info
  struct ptreeinfo buf[NPROC];
  int count = procinfo(buf, max);

  // Copy from kernel buffer to user space
  struct proc *p = myproc();
  if(copyout(p->pagetable, addr, (char *)buf,
             count * sizeof(struct ptreeinfo)) < 0)
    return -1;

  return count;
}

uint64
sys_pgaccess(void)
{
  uint64 start_va;
  int npages;
  uint64 uaddr;
  unsigned int mask = 0;
  struct proc *p = myproc();

  argaddr(0, &start_va);
  argint(1, &npages);
  argaddr(2, &uaddr);

  if(npages < 0 || npages > 32)
    return -1;

  for(int i = 0; i < npages; i++){
    uint64 va = start_va + (uint64)i * PGSIZE;
    if(va >= MAXVA)
      return -1;
    pte_t *pte = walk(p->pagetable, va, 0);
    if(pte != 0 && (*pte & PTE_V) && (*pte & PTE_A)){
      mask |= (1U << i);
      *pte &= ~PTE_A;
    }
  }

  sfence_vma();

  if(copyout(p->pagetable, uaddr, (char *)&mask, sizeof(mask)) < 0)
    return -1;
  return 0;
}
