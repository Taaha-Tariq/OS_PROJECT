#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

static struct pstat st;

static void
check(char *name, int cond) {
  printf("%s: %s\n", name, cond ? "PASS" : "FAIL");
}

static int mytickets(void) {
  getpinfo(&st);
  int me = getpid();
  for(int i = 0; i < NPROC; i++)
    if(st.inuse[i] && st.pid[i] == me)
      return st.tickets[i];
  return -1;
}

int main(void) {
  int status;

  check("fresh process gets DEFAULT_TICKETS", mytickets() == DEFAULT_TICKETS);
  // bound checks for the setticket syscall
  check("INT_MAX rejected", settickets(2147483647) == -1);
  check("INT_MIN+1 rejected", settickets(-2147483647) == -1);
  check("settickets(0) rejected",     settickets(0) == -1);
  check("settickets(-5) rejected",    settickets(-5) == -1);
  check("settickets(10001) rejected", settickets(10001) == -1);
  check("settickets(1) accepted",     settickets(1) == 0);
  check("settickets(10000) accepted", settickets(10000) == 0);

  settickets(5);
  check("rejected call keeps old value", settickets(0) == -1 && mytickets() == 5);

  // Inheritance check (the child should inherit 37 tickets)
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

  // Grandchild inheritance and the child change doesnt affect parent
  settickets(55);
  if(fork() == 0){
    if(fork() == 0){
      exit(mytickets() == 55 ? 0 : 1);      // Grandchild
    }
    wait(&status);
    int gc_ok = (status == 0);
    settickets(7);                           // Child changes its own value
    exit(gc_ok && mytickets() == 7 ? 0 : 1);
  }
  wait(&status);
  check("grandchild inherited 55, child changed to 7", status == 0);
  check("parent still 55", mytickets() == 55);

  // Parent changes after fork
  int pid2 = fork();
  if(pid2 == 0){
    pause(10);                               // Letting parent change itself
    exit(mytickets() == 55 ? 0 : 1);
  }

  settickets(99);
  wait(&status);
  check("child unaffected by parent's later change", status == 0);

  // Bad user pointer (must fail cleanly)
  check("getpinfo(bad pointer) == -1", getpinfo((struct pstat*)0x7000000000UL) == -1);

  printf("done\n");
  exit(0);
}