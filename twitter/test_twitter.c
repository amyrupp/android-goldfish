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

/*******************************************************************************/

#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#include "twitter.h"

int main(int argc, char *argv[])
{
    int repeat = 500000;
    int i = 0;
    unsigned long long sum = 0;

    twitter_init();

    char who = 0;
    if(argc > 1) {
        who = argv[1][0];
    } else {
        srand(time(NULL));
        who = (char) (0x30 + rand() % 10); // ASCII [0-9]
    }

    unsigned long long last = 0;
    do {
        tweet_t tweet = { 0 };
        strncpy(tweet.msg, &who, 1);
        int ret = 0;
        ret = send_tweet(&tweet);
        if (ret != 0) {
            fprintf(stderr,"Sending failed: %s\n", strerror(errno));
            return 1;
        }
        if (i == 0) {
            last = tweet.tsc;
            continue;
        }
        sum += (tweet.tsc - last);
        last = tweet.tsc;
    } while(i++ < repeat);

    fprintf(stderr, "successive msgs realized every %016lld ticks on average (%d repetitions)\n",
            sum/repeat, repeat);

    twitter_fini();

    return 0;
}
