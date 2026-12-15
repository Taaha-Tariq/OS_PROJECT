#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct pstat st;

static void
check(char *name, int cond)
{
  printf("%s: %s\n", name, cond ? "PASS" : "FAIL");
}

int
main(void)
{
  // bounds
  check("settickets(0) rejected",     settickets(0) == -1);
  check("settickets(-5) rejected",    settickets(-5) == -1);
  check("settickets(10001) rejected", settickets(10001) == -1);
  check("settickets(1) accepted",     settickets(1) == 0);
  check("settickets(10000) accepted", settickets(10000) == 0);

  // inheritance
  settickets(37);
  int pid = fork();
  if(pid == 0){
    getpinfo(&st);
    int me = getpid(), ok = 0;
    for(int i = 0; i < NPROC; i++)
      if(st.inuse[i] && st.pid[i] == me)
        ok = (st.tickets[i] == 37);
    check("child inherited 37 tickets", ok);
    exit(0);
  }
  wait(0);

  // default for a fresh process: the shell's own value
  settickets(DEFAULT_TICKETS);
  printf("done\n");
  exit(0);
}