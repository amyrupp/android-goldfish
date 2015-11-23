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
#include "twitter.h"

#define  TWITTER_PIPE_NAME  "twitter"

static Pipe twitter_pipe[1] = { 0 };
static int  twitter_fd = 0;

/*******************************************************************************/
// open pipe to host

int twitter_init(void)
{
    if (pipe_open(twitter_pipe, TWITTER_PIPE_NAME) < 0) {
        D("Could not open '%s' pipe: %s\n", TWITTER_PIPE_NAME, strerror(errno));
        return 1;
    }
    printf("Connected to '%s' pipe\n", TWITTER_PIPE_NAME);

    return 0;
}

/*******************************************************************************/
// send short message to host

int send_tweet(tweet_t * const tweet)
{
    unsigned long long now = time_stamp();
    int ret = 0;

    if(tweet == NULL) {
        fprintf(stderr,"No tweet to send\n");
        return 1;
    }

    tweet->tsc = now;
    ret = pipe_send(twitter_pipe, (void *) tweet, sizeof(tweet_t));

    D(stderr, "tweet send : %016lld : %s \n", tweet->tsc, tweet->msg);

    if (ret < 0) {
        fprintf(stderr,"Sending tweet failed: %s\n", strerror(errno));
        return 1;
    }

    return 0;
}

/*******************************************************************************/
// receive short message from host

int recv_tweet(tweet_t *const tweet)
{
    unsigned long long now = time_stamp();
    int ret = 0;

    if(tweet == NULL) {
        fprintf(stderr,"No tweet to send\n");
        return 1;
    }

    tweet->tsc = now;
    ret = pipe_recv(twitter_pipe, (void *) tweet, sizeof(tweet_t));

    D("tweet recv : %016lld : %s \n", tweet->tsc, tweet->msg);

    if (ret < 0) {
        fprintf(stderr,"Receiving tweet failed: %s\n", strerror(errno));
        return 1;
    }

    return 0;
}

/*******************************************************************************/
// close pipe to host

int twitter_fini(void)
{
    fprintf(stderr, "Closing %s pipe\n", TWITTER_PIPE_NAME);
    pipe_close(twitter_pipe);

    return 0;
}
