#define _GNU_SOURCE

#include "tv_speed.h"

#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define JAVASCRIPT_THREAD "rn-js"
#define WATCH_NANOSECONDS 200000LL
#define IDLE_NANOSECONDS 1000000LL
#define SEARCH_TICKS 20
#define SHORTEST_WAIT_NANOSECONDS 100000LL
#define PROBE_ROUNDS 12
#define PROBE_STEPS 200000
#define PROBE_CELLS 4096
/* The probe on the computer the slowness of the TVs was read on. */
#define REFERENCE_PROBE_NANOSECONDS 509000.0

typedef struct {
  pid_t thread;
  clockid_t clock;
  double slowness;
  int64_t seen;
  int64_t owed;
} SlowThread;

static SlowThread threads[2];
static _Atomic int64_t waits[2];

static int64_t nanoseconds(clockid_t clock) {
  struct timespec time;
  if (clock_gettime(clock, &time) != 0) return -1;
  return time.tv_sec * 1000000000LL + time.tv_nsec;
}

static struct timespec duration(int64_t value) {
  return (struct timespec){.tv_sec = value / 1000000000LL, .tv_nsec = value % 1000000000LL};
}

static void waitOut(int signal, siginfo_t *info, void *context) {
  (void)signal;
  (void)context;
  int before = errno;
  int64_t owed = atomic_exchange(&waits[info->si_value.sival_int & 1], 0);
  struct timespec left = duration(owed);
  while (nanosleep(&left, &left) != 0) continue;
  errno = before;
}

static void hold(int index, int64_t owed) {
  siginfo_t info = {.si_signo = SIGRTMIN, .si_code = SI_QUEUE, .si_pid = getpid(), .si_uid = getuid()};
  info.si_value.sival_int = index;
  atomic_store(&waits[index], owed);
  syscall(SYS_rt_tgsigqueueinfo, getpid(), threads[index].thread, SIGRTMIN, &info);
}

/* Linux's encoding of the processor time clock of any thread of the process:
 * pthread_getcpuclockid gives it for a pthread_t, which only its owner has. */
static clockid_t clockOf(pid_t thread) {
  return (clockid_t)(~(unsigned)thread << 3 | 6);
}

static void follow(SlowThread *slow, pid_t thread, double slowness) {
  *slow = (SlowThread){.thread = thread, .clock = clockOf(thread), .slowness = slowness};
  slow->seen = nanoseconds(slow->clock);
}

static bool isJavascript(const char *thread) {
  char path[64];
  char name[32] = "";
  snprintf(path, sizeof path, "/proc/self/task/%.16s/comm", thread);
  FILE *file = fopen(path, "re");
  if (file == NULL) return false;
  bool read = fgets(name, sizeof name, file) != NULL;
  fclose(file);
  return read && strcmp(name, JAVASCRIPT_THREAD "\n") == 0;
}

static pid_t javascriptThread(void) {
  pid_t found = 0;
  DIR *tasks = opendir("/proc/self/task");
  if (tasks == NULL) return 0;
  for (struct dirent *entry = readdir(tasks); entry != NULL && found == 0; entry = readdir(tasks)) {
    if (isJavascript(entry->d_name)) found = atoi(entry->d_name);
  }
  closedir(tasks);
  return found;
}

static bool charge(int index) {
  SlowThread *slow = &threads[index];
  if (slow->thread == 0) return false;
  int64_t taken = nanoseconds(slow->clock);
  if (taken < 0) {
    slow->thread = 0;
    atomic_store(&waits[index], 0);
    return false;
  }
  int64_t worked = taken - slow->seen;
  if (worked <= 0) return false;
  slow->seen = taken;
  slow->owed += (int64_t)((double)worked * (slow->slowness - 1));
  if (slow->owed >= SHORTEST_WAIT_NANOSECONDS && atomic_load(&waits[index]) == 0) {
    hold(index, slow->owed);
    slow->owed = 0;
  }
  return true;
}

static void *watch(void *data) {
  double javascript = *(double *)data;
  pthread_setname_np(pthread_self(), "tv-speed");
  for (unsigned tick = 0;; ++tick) {
    bool worked = charge(0);
    worked = charge(1) || worked;
    if (threads[1].thread == 0 && tick % SEARCH_TICKS == 0) {
      pid_t thread = javascriptThread();
      if (thread != 0) follow(&threads[1], thread, javascript);
    }
    struct timespec pause = duration(worked ? WATCH_NANOSECONDS : IDLE_NANOSECONDS);
    nanosleep(&pause, NULL);
  }
}

/* What an interpreter does most: a load, a branch on it and a little arithmetic. */
static int64_t probe(void) {
  static uint32_t cells[PROBE_CELLS];
  for (uint32_t cell = 0; cell < PROBE_CELLS; ++cell) cells[cell] = cell * 2654435761U;
  int64_t fastest = INT64_MAX;
  volatile uint32_t result = 0;
  for (int round = 0; round < PROBE_ROUNDS; ++round) {
    int64_t start = nanoseconds(CLOCK_THREAD_CPUTIME_ID);
    uint32_t value = (uint32_t)round;
    for (int step = 0; step < PROBE_STEPS; ++step) {
      uint32_t cell = cells[value % PROBE_CELLS];
      value = (cell & 64) != 0 ? value * 31 + cell : value ^ (cell >> 3);
    }
    result = value;
    int64_t taken = nanoseconds(CLOCK_THREAD_CPUTIME_ID) - start;
    if (taken < fastest) fastest = taken;
  }
  (void)result;
  return fastest;
}

static double onThisComputer(double slowness, double speed) {
  double here = slowness * speed;
  return here < 1 ? 1 : here;
}

void tvSpeedStart(TvSlowness slowness) {
  static double javascript;
  struct sigaction action = {.sa_sigaction = waitOut, .sa_flags = SA_SIGINFO | SA_RESTART};
  double speed = REFERENCE_PROBE_NANOSECONDS / (double)probe();
  javascript = onThisComputer(slowness.javascript, speed);
  double mainLoop = onThisComputer(slowness.mainLoop, speed);
  fprintf(stderr, "rn-tizen-simulator: at a TV's speed, main loop %.1f times slower, JavaScript %.1f times\n", mainLoop,
          javascript);
  sigemptyset(&action.sa_mask);
  sigaction(SIGRTMIN, &action, NULL);
  follow(&threads[0], gettid(), mainLoop);
  pthread_t watcher;
  if (pthread_create(&watcher, NULL, watch, &javascript) == 0) pthread_detach(watcher);
}
