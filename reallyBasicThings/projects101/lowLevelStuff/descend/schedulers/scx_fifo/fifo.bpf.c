/* SPDX-License-Identifier: GPL-2.0 */
/*

    'Sup? Today we're fucking with schedulers since Linux lets us and disclaimer:
    I have no fucking idea wtf I am currently doing if your rig explodes 
    it's not on me 
    Required shit:  bpftools (arch package name is bpf dunno for other)

    A small sched_ext FIFO scheduler, inspired by Linux's scx_simple.
 
    Idea is:
    Runnable tasks enter the kernel's shared FIFO dispatch queue
    Each gets a default time slice, then can be queued again
    This is FIFO of runnable slices, not non-preemptive FCFS to process completion 
    Other scheduler classes, CPU affinity, and multiple CPUs also affect execution order.
 
    SWITCH_PARTIAL keeps normal tasks on Linux's regular scheduler. Only tasks
    explicitly using SCHED_EXT are managed here.

    use : cat /sys/kernel/sched_ext/root/ops to see the Shitty_Scheduler.

  */

#include <scx/common.bpf.h>

char _license[] SEC("license") = "GPL";
UEI_DEFINE(uei);

void BPF_STRUCT_OPS(fifo_enqueue, struct task_struct *task, u64 flags)
{
    /* The kernel drains its built-in global queue onto per-CPU queues. */
    scx_bpf_dsq_insert(task, SCX_DSQ_GLOBAL, SCX_SLICE_DFL, flags);
}

void BPF_STRUCT_OPS(fifo_exit, struct scx_exit_info *info)
{
    UEI_RECORD(uei, info);
}

SCX_OPS_DEFINE(fifo_ops,
    .enqueue = (void *)fifo_enqueue,
    .exit = (void *)fifo_exit,
    .flags = SCX_OPS_SWITCH_PARTIAL,
    .name = "Shitty_Scheduler");
