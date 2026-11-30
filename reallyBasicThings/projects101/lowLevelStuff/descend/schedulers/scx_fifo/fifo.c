/* SPDX-License-Identifier: GPL-2.0 
    Load the BPF scheduler and keep it attached until Ctrl-C or an error. 

    to run /buid/thingies you need sudo tho (it's kernel stuff ofc you need sudo) 
*/
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <scx/common.h>
#include "fifo.bpf.skel.h"

static volatile sig_atomic_t stop;

static void request_stop(int signal_number)
{
    (void)signal_number;
    stop = 1;
}

int main(void)
{
    struct fifo *skel;
    struct bpf_link *link;
    __u64 exit_code;

    signal(SIGINT, request_stop);
    signal(SIGTERM, request_stop);

    skel = SCX_OPS_OPEN(fifo_ops, fifo);
    
    SCX_OPS_LOAD(skel, fifo_ops, fifo, uei);
    
    link = SCX_OPS_ATTACH(skel, fifo_ops, fifo);

    puts("FIFO scheduler attached partially (Hope so); Ctrl-C to stop.");
    puts("Only tasks with the SCHED_EXT policy use this scheduler.");
    fflush(stdout);
    
    while (!stop && !UEI_EXITED(skel, uei)) { sleep(1); }

    bpf_link__destroy(link);
    
    exit_code = UEI_REPORT(skel, uei);
    
    fifo__destroy(skel);
    
    return(exit_code ? 1 : 0);
}
