#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "kernel/pstat.h"
#include "user/user.h"

#define MAXC 16

static struct pstat prev, cur;

static int
find(struct pstat *s, int pid)
{
  for(int i = 0; i < NPROC; i++)
    if(s->inuse[i] && s->pid[i] == pid)
      return i;
  return -1;
}

int
main(int argc, char *argv[])
{
  if(argc < 4){
    fprintf(2, "usage: lotterytest <window_ticks> <reps> <t1> <t2> ...\n");
    exit(1);
  }
  int window = atoi(argv[1]);
  int reps   = atoi(argv[2]);
  int n      = argc - 3;
  if(n > MAXC){ fprintf(2, "too many children\n"); exit(1); }

  int tk[MAXC], pids[MAXC];

  settickets(1000);                       // parent barely competes

  for(int i = 0; i < n; i++){
    tk[i] = atoi(argv[i + 3]);
    int pid = fork();
    if(pid < 0){ fprintf(2, "fork failed\n"); exit(1); }
    if(pid == 0){
      if(settickets(tk[i]) < 0){ fprintf(2, "bad tickets\n"); exit(1); }
      volatile unsigned long x = 0;
      for(;;) x++;                     // CPU-bound
    }
    pids[i] = pid;
  }

  printf("TICKETS");
  for(int i = 0; i < n; i++) printf(" %d", tk[i]);
  printf("\n");

  pause(5);                            // warm-up
  getpinfo(&prev);

  for(int r = 0; r < reps; r++){
    pause(window);
    getpinfo(&cur);
    printf("DATA window=%d run=%d ticks:", window, r + 1);
    for(int i = 0; i < n; i++){
      int a = find(&prev, pids[i]), b = find(&cur, pids[i]);
      int d = (a < 0 || b < 0) ? 0 : cur.ticks[b] - prev.ticks[a];
      printf(" %d", d);
    }
    printf("\n");
    memmove(&prev, &cur, sizeof(prev));   // next window starts here
  }

  for(int i = 0; i < n; i++) kill(pids[i]);
  for(int i = 0; i < n; i++) wait(0);
  exit(0);
}