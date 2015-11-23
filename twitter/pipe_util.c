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

#include <sys/socket.h>
#include <netinet/in.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stddef.h>
#include <stdio.h>

#include "pipe_util.h"

#ifdef __X86__
unsigned long long time_stamp(void)
{
    unsigned int low = 0;
    unsigned int hi = 0;
    __asm__ __volatile__ ("rdtsc" : "=a"(low), "=d"(hi));
    return ((unsigned long long)low) | (((unsigned long long)hi)<<32 );
}
#else
#include <time.h>
unsigned long long time_stamp(void)
{
    struct timespec  tm;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &tm);
    unsigned long long t = (unsigned long long) tm.tv_nsec;
    t += (unsigned long long)tm.tv_sec * 1e9;

    return t;
}
#endif

int
pipe_open( Pipe*  pipe, const char* pipename )
{
    pipe->socket = qemu_pipe_open(pipename);
    if (pipe->socket < 0) {
        fprintf(stderr, "%s: Could not open '%s' pipe: %s\n", __FUNCTION__, pipename, strerror(errno));
        return -1;
    }
    return 0;
}

int
pipe_send( Pipe*  pipe, const void* buff, size_t  bufflen )
{
    int ret;
    const uint8_t* ptr = buff;
    while (bufflen > 0) {
        ret = write(pipe->socket, ptr, bufflen);
        if (ret < 0) {
            if (errno == EINTR)
                continue;
            fprintf(stderr, "%s: error: %s\n", __FUNCTION__, strerror(errno));
            return -1;
        }
        if (ret == 0) {
            fprintf(stderr, "%s: disconnection!\n", __FUNCTION__);
            return -1;
        }
        ptr     += ret;
        bufflen -= ret;
    }
    return 0;
}

int
pipe_recv( Pipe*  pipe, void* buff, size_t bufflen )
{
    int  ret;

    for (;;) {
        ret = read(pipe->socket, buff, bufflen);
        if (ret < 0) {
            if (errno == EINTR)
                continue;
            fprintf(stderr, "%s: error: %s\n", __FUNCTION__, strerror(errno));
            return -1;
        }
        if (ret == 0) {
            fprintf(stderr, "%s: disconnection!\n", __FUNCTION__);
            return -1;
        }
        break;
    }
    return ret;
}

void
pipe_close( Pipe*  pipe )
{
    if (pipe->socket >= 0) {
        close(pipe->socket);
        pipe->socket = -1;
    }
}
