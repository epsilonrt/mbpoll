/* Runs mbpoll on a pseudo-terminal and plays the slaves at the other end.
   test_rtu path/to/mbpoll */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) {                                                               \
      fprintf (stderr, "%s:%d: failed: %s\n%s\n", __FILE__, __LINE__, #cond, out); \
      exit (EXIT_FAILURE);                                                       \
    }                                                                            \
  } while (0)

static const char * mbpoll;
static char out[8192];     /* what mbpoll printed */
static int status;         /* its exit status */
static double duration;    /* in s */
static uint8_t request[256];
static int requests;       /* number of requests received */

/* What the slaves do */
static int late_request;   /* number of the request answered after 300 ms, or 0 */
static int answer_all;     /* responds to a broadcast, unlike the specification */
static int answer_as;      /* slave address in this response */

static double now (void) {
  struct timespec t;
  clock_gettime (CLOCK_MONOTONIC, &t);
  return t.tv_sec + t.tv_nsec * 1e-9;
}

static size_t add_crc (uint8_t * b, size_t n) {
  uint16_t crc = 0xFFFF;
  size_t i;
  int k;

  for (i = 0; i < n; i++) {
    crc ^= b[i];
    for (k = 0; k < 8; k++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xA001 : crc >> 1;
    }
  }
  b[n] = crc & 0xFF;
  b[n + 1] = crc >> 8;
  return n + 2;
}

/* The value of each register is 1000 + its address, except the float 1269349 at the
   addresses 200 and 201. The slaves above 100 never respond. */
static void respond (int fd) {
  uint8_t rsp[256];
  size_t n = 6;
  int i, addr = (request[2] << 8) + request[3], nb = (request[4] << 8) + request[5];

  requests++;
  if (request[0] > 100 || (request[0] == 0 && !answer_all)) {
    return;
  }
  memcpy (rsp, request, 6);
  if (request[1] == 3) {
    rsp[2] = 2 * nb;
    n = 3;
    for (i = addr; i < addr + nb; i++) {
      const int v = i == 200 ? 0xF328 : i == 201 ? 0x499A : 1000 + i;
      rsp[n++] = v >> 8;
      rsp[n++] = v & 0xFF;
    }
  }
  if (request[0] == 0) {
    rsp[0] = answer_as;
  }
  n = add_crc (rsp, n);
  if (requests == late_request) {
    usleep (300000);
  }
  if (write (fd, rsp, n) != (ssize_t) n) {
    perror ("write");
    exit (EXIT_FAILURE);
  }
}

/* Runs mbpoll with these arguments, the port is added after the first of them */
static void run (const char * options, ...) {
  char * argv[32] = { (char *) mbpoll, (char *) "-m", (char *) "rtu", (char *) "-b38400" };
  int argc = 4, fd, keep, p[2];
  size_t len = 0, got = 0;
  struct termios tio;
  char * s, * copy = strdup (options), * save = NULL;
  const char * name;
  const double start = now ();
  pid_t pid;

  out[0] = '\0';
  requests = 0;
  fd = posix_openpt (O_RDWR | O_NOCTTY);
  CHECK (fd >= 0 && grantpt (fd) == 0 && unlockpt (fd) == 0);
  name = ptsname (fd);
  keep = open (name, O_RDWR | O_NOCTTY);
  CHECK (keep >= 0 && tcgetattr (keep, &tio) == 0);
  cfmakeraw (&tio);
  CHECK (tcsetattr (keep, TCSANOW, &tio) == 0);
  for (s = strtok_r (copy, " ", &save); s && argc < 30; s = strtok_r (NULL, " ", &save)) {
    argv[argc++] = strcmp (s, "PORT") ? s : (char *) name;
  }
  argv[argc] = NULL;
  CHECK (pipe (p) == 0);
  pid = fork ();
  CHECK (pid >= 0);
  if (pid == 0) {
    dup2 (p[1], 1);
    dup2 (p[1], 2);
    close (p[0]);
    close (p[1]);
    execv (mbpoll, argv);
    _exit (127);
  }
  close (p[1]);
  for (;;) {
    struct pollfd f[2] = { { p[0], POLLIN, 0 }, { fd, POLLIN, 0 } };

    CHECK (poll (f, 2, 10000) > 0);
    if (f[1].revents & POLLIN) {
      const ssize_t n = read (fd, request + got, sizeof (request) - got);

      CHECK (n > 0);
      got += n;
      if (got >= 8 && got >= (size_t) (request[1] == 16 ? 9 + request[6] : 8)) {
        respond (fd);
        got = 0;
      }
    }
    else if (f[0].revents) {
      const ssize_t n = read (p[0], out + len, sizeof (out) - 1 - len);

      if (n <= 0) {
        break;
      }
      len += n;
      out[len] = '\0';
    }
  }
  CHECK (waitpid (pid, &status, 0) == pid);
  status = WIFEXITED (status) ? WEXITSTATUS (status) : -1;
  duration = now () - start;
  close (p[0]);
  close (keep);
  close (fd);
  free (copy);
}

int main (int argc, char ** argv) {
  if (argc < 2) {
    return EXIT_FAILURE;
  }
  mbpoll = argv[1];

  run ("-a1 -r1 -c2 -1 PORT");
  CHECK (status == 0 && strstr (out, "[1]: \t1000\n[2]: \t1001\n"));

  /* The first response is late: the values must not be printed for other registers */
  late_request = 1;
  run ("-a1 -r1,20,40,60 -o0.2 -1 PORT");
  late_request = 0;
  CHECK (requests == 4 && status == 1);
  CHECK (strstr (out, "failed") && !strstr (out, "[1]:"));
  CHECK (strstr (out, "[20]: \t1019\n[40]: \t1039\n[60]: \t1059\n"));

  /* An absent slave does not delay a slave that responds by more than a time-out */
  run ("-a101,1 -r1 -o0.3 -1 PORT");
  CHECK (requests == 2 && strstr (out, "[1]: \t1000\n") && duration < 1.2);

  /* Broadcast: no response, no error, and no need to wait for the time-out */
  run ("-a0 -Q -r5 -o3 PORT 7");
  CHECK (requests == 1 && request[0] == 0 && request[1] == 6 && request[5] == 7);
  CHECK (status == 0 && strstr (out, "Written 1 references") && duration < 1.0);
  run ("-a0 -Q -r5 -o3 PORT 7 8 9");
  CHECK (request[1] == 16 && status == 0 && strstr (out, "Written 3 references"));
  /* With -X, a response is expected */
  run ("-a0 -Q -X -r5 -o0.3 PORT 7");
  CHECK (status == 1);
  answer_all = 1;
  run ("-a0 -Q -X -r5 -o0.3 PORT 7");
  CHECK (status == 0);
  /* Without -X, a device that responds with its own address is not an error (#39) */
  answer_as = 2;
  run ("-a0 -Q -r5 -o0.3 PORT 7");
  CHECK (status == 0 && strstr (out, "Written 1 references"));
  /* An ordinary write without a response is an error */
  run ("-a101 -r5 -o0.2 PORT 7");
  CHECK (status == 1);

  /* Negative values, as in the help */
  run ("-a1 -r5 -t4:int16 PORT -- -5");
  CHECK (status == 0 && requests == 1 && request[4] == 0xFF && request[5] == 0xFB);
  run ("-a1 -r5 -t4:int16 PORT -- 1 -5");
  CHECK (status == 0 && request[5] == 2 && request[8] == 1 && request[9] == 0xFF);

  /* All the digits of a float */
  run ("-a1 -t4:float -r201 -1 PORT");
  CHECK (status == 0 && strstr (out, "[201]: \t1269349\n"));

  /* 32-bit values: the order of the words does not depend on the host. The
     registers 1 to 4 hold 0x03E8, 0x03E9, 0x03EA and 0x03EB */
  run ("-a1 -t4:int -r1 -c2 -1 PORT");
  CHECK (status == 0 && strstr (out, "[1]: \t65602536\n[3]: \t65733610\n"));
  run ("-a1 -t4:int -B -r1 -c2 -1 PORT");
  CHECK (status == 0 && strstr (out, "[1]: \t65537001\n[3]: \t65668075\n"));
  run ("-a1 -t4:int -r5 PORT -- 305419896 -2");
  CHECK (status == 0 && memcmp (request + 7, "\x56\x78\x12\x34\xFF\xFE\xFF\xFF", 8) == 0);
  run ("-a1 -t4:int -B -r5 PORT 305419896");
  CHECK (status == 0 && memcmp (request + 7, "\x12\x34\x56\x78", 4) == 0);
  run ("-a1 -t4:float -r5 PORT 1269349");
  CHECK (status == 0 && memcmp (request + 7, "\xF3\x28\x49\x9A", 4) == 0);
  run ("-a1 -t4:float -B -r5 PORT 1269349");
  CHECK (status == 0 && memcmp (request + 7, "\x49\x9A\xF3\x28", 4) == 0);

  /* Mistakes: a message, and nothing sent */
  run ("-a1 -t4int -1 PORT");
  CHECK (status == 1 && requests == 0 && strstr (out, "Illegal function: 4int"));
  run ("-a1 -t4:float -c63 -1 PORT");
  CHECK (status == 1 && requests == 0 && strstr (out, "62 at most"));
  run ("-a1 -t4:float -c62 -1 PORT");
  CHECK (status == 0 && requests == 1);

  puts ("All tests passed.");
  return EXIT_SUCCESS;
}
