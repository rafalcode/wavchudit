/* Shared parsing of time points given on the command line: [[H:]mm:]ss[.hh]
 * so 90, 1:30 and 0:01:30.00 are all the same time point. Hours are folded into the minutes.
 * After the dot is a decimal fraction: .5 and .500 are both 50 hundreths. Digits past the second are dropped. */
#ifndef TIMEPARS_H
#define TIMEPARS_H

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static inline void parsetp(const char *str, int *mins, int *secs, int *huns)
{
    const char *c;
    int cols=0, digs=0;

    *mins=*secs=*huns=0;
    for(c=str; *c != '\0' && *c != '.'; ++c) {
        if(*c == ':' && cols<2) { /* so what we took for seconds was minutes (or hours) */
            cols++;
            *mins = *mins*60 + *secs;
            *secs=0;
        } else if(*c >= '0' && *c <= '9') {
            digs++;
            *secs = *secs*10 + (*c-'0');
        } else
            goto malformed;
    }
    if(*c == '.') {
        int mult=10;
        for(++c; *c != '\0'; ++c) {
            if(*c < '0' || *c > '9')
                goto malformed;
            digs++;
            *huns += mult*(*c-'0');
            mult /= 10; /* 10, 1 and then 0 for all the rest */
        }
    }
    if(digs)
        return;

malformed:
    fprintf(stderr, "Time point \"%s\" is malformed, it should be [[H:]mm:]ss[.hh]\n", str);
    exit(EXIT_FAILURE);
}

/* Time point to byte offset in the audio data. Works in whole captures (one sample for every channel),
 * so that we never cut inside a sample, nor swap the channels over. */
static inline int tp2bytes(int mins, int secs, int huns, int sampfq, int nchans, int bipsamp)
{
    long long caps=(long long)sampfq*(mins*60LL + secs) + (long long)huns*sampfq/100;
    long long byts=caps*nchans*(bipsamp/8);

    if(byts > INT_MAX) {
        fprintf(stderr, "Time point is too far in: over the 2GB these tools can handle.\n");
        exit(EXIT_FAILURE);
    }
    return (int)byts;
}

#endif
