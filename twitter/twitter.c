/*
 * Copyright (C) 2011 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Twitter implements a very simple abstraction over a qemu-pipe,
 * with the purpose of creating uniform time-stamped logs on the host.
 */

#include <errno.h>
#include <string.h>
#include <stddef.h>
#include <stdio.h>
#include "pipe_util.h"
#include <hardware/twitter.h>
#include <cutils/log.h>

// #define DEBUG_TWITTER 1

/*******************************************************************************/

// NOTE: This structure is shared with host-side (AndroidEmu) code
struct _tweet_t_ {
    unsigned long long tsc;
    char msg[MAX_TWEET_LEN];
};
typedef struct _tweet_t_ tweet_t;

static Pipe twitter_pipe[1] = { { 0 } };
static int  twitter_fd = 0;

#define  TWITTER_PIPE_NAME  "twitter"

/*******************************************************************************/

#ifdef __X86__
unsigned long long time_stamp(void)
{
  unsigned long low = 0;
  unsigned long hi = 0;
  __asm__ __volatile__ ("rdtsc" : "=a"(low), "=d"(hi));
  return ((unsigned long long)low) | (((unsigned long long)hi)<<32 );
}
#else
#include <time.h>
unsigned long long time_stamp(void)
{
    struct timespec tm;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &tm);
    unsigned long long t = (unsigned long long) tm.tv_nsec;
    t += (unsigned long long) tm.tv_sec * 1e9;
    return t;
}
#endif

/*******************************************************************************/
// open pipe to host

int twitter_init(void)
{
    if (pipe_open(twitter_pipe, TWITTER_PIPE_NAME) < 0) {
      ALOGE("Could not open '%s' pipe: %s", TWITTER_PIPE_NAME, strerror(errno));
      return -1;
    }
    ALOGD("Opened '%s' pipe", TWITTER_PIPE_NAME);

    return 0;
}

/*******************************************************************************/
// send short message to host

int send_tweet(const char *msg)
{
  tweet_t tweet = { .tsc = 0, .msg = { 0 } };

  // copy full message and timestamp
  if(msg != NULL)
    memcpy((void*)tweet.msg, (void*)msg, MAX_TWEET_LEN);
  tweet.tsc = time_stamp();

  if (pipe_send(twitter_pipe, (void *) &tweet, sizeof(tweet_t)) != 0) {
    ALOGE("Sending tweet failed: %s", strerror(errno));
    return -1;
  }

#ifdef DEBUG_TWITTER
  ALOGD("H: %-16llu G: %-16llu %s", 0ULL, tweet.tsc, tweet.msg);
#endif // DEBUG_TWITTER

  return 0;
}

/*******************************************************************************/
// receive short message from host

int recv_tweet(char **msg)
{
  tweet_t tweet = { .tsc = 0, .msg = { 0 } };

  if (pipe_recv(twitter_pipe, (void *) &tweet, sizeof(tweet_t)) != 0) {
    ALOGE("Receiving tweet failed: %s", strerror(errno));
    return -1;
  }

  unsigned long long now = time_stamp();

  // copy full message and timestamp
  if(msg != NULL && *msg != NULL)
    memcpy((void *)*msg, (void *)tweet.msg, MAX_TWEET_LEN);
  tweet.tsc = now;

#ifdef DEBUG_TWITTER
  ALOGD("H: %-16llu G: %-16llu %s", tweet.tsc, now, tweet.msg);
#endif // DEBUG_TWITTER

  return 0;
}

/*******************************************************************************/
// poll
int twitter_poll( void )
{
    unsigned long long now = time_stamp();
    int ret = 0;

    ALOGE("H: %-16llu G: %-16llu %s", 0ULL, 0ULL, "polling twitter unimplemented");

    return 0;
}

/*******************************************************************************/
// close pipe to host

int twitter_fini(void)
{
  pipe_close(twitter_pipe);
  ALOGD("Closed '%s' pipe", TWITTER_PIPE_NAME);

  return 0;
}
