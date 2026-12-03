#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/riscv.h"
#include "kernel/memlayout.h"
#include "user/user.h"

void
ugetpid_test()
{
  int i;
  printf("ugetpid_test starting\n");
  
  if (getpid() != ugetpid()) {
    printf("ugetpid() failed in initial process: getpid()=%d, ugetpid()=%d\n", getpid(), ugetpid());
    exit(1);
  }

  for (i = 0; i < 64; i++) {
    int ret = fork();
    if (ret != 0) {
      wait(&ret);
      if (ret != 0)
        exit(1);
      continue;
    }
    if (getpid() != ugetpid()) {
      printf("ugetpid() failed: getpid()=%d, ugetpid()=%d\n", getpid(), ugetpid());
      exit(1);
    }
    exit(0);
  }
  printf("ugetpid_test: OK\n");
}

void
pgaccess_test()
{
  char *buf;
  unsigned int abits;
  printf("pgaccess_test starting\n");

  buf = malloc(32 * PGSIZE);
  if (buf == 0) {
    printf("pgaccess_test: malloc failed\n");
    exit(1);
  }
  if (pgaccess(buf, 32, &abits) < 0) {
    printf("pgaccess_test: pgaccess failed\n");
    exit(1);
  }
  buf[PGSIZE * 1] += 1;
  buf[PGSIZE * 2] += 1;
  buf[PGSIZE * 30] += 1;
  if (pgaccess(buf, 32, &abits) < 0) {
    printf("pgaccess_test: pgaccess failed\n");
    exit(1);
  }
  if (abits != ((1 << 1) | (1 << 2) | (1 << 30))) {
    printf("pgaccess_test: incorrect access bits set (%x)\n", abits);
    exit(1);
  }
  // Verify PTE_A bits were cleared by the previous pgaccess() call.
  if (pgaccess(buf, 32, &abits) < 0) {
    printf("pgaccess_test: pgaccess failed\n");
    exit(1);
  }
  if (abits != 0) {
    printf("pgaccess_test: access bits not cleared (%x)\n", abits);
    exit(1);
  }
  free(buf);
  printf("pgaccess_test: OK\n");
}

int
main(int argc, char *argv[])
{
  printf("pgtbltest: start\n");
  ugetpid_test();
  pgaccess_test();
  printf("pgtbltest: OK\n");
  exit(0);
}
