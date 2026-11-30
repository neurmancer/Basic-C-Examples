# Scheduler Fuckery: FIFO Edition

> A tiny `sched_ext` scheduler inspired by `scx_simple`. `fifo.bpf.c` queues
> runnable tasks; `fifo.c` loads that shit into the kernel.

This is FIFO for **time slices**, not "one process runs until it dies". It uses
partial mode, so only tasks explicitly set to `SCHED_EXT` use it.

## Build the thing

You'll need a kernel with `sched_ext` and BTF, Clang with BPF support, bpftool,
libbpf, libelf, zlib, zstd and pkg-config.
On Arch, bpftool is in the `bpf` package.

```sh
git clone https://github.com/sched-ext/scx-c-examples.git ../scx-c-examples
make
```

Already have the headers? Use `make SCX_DIR=/path/to/scx-c-examples` instead.
`make` also generates editor settings using `configure_editor.c`.

## Fuck around (responsibly)

Run the loader in one terminal:

```sh
sudo ./build/fifo
```

In another terminal, check the scheduler and throw a task at it:

```sh
cat /sys/kernel/sched_ext/state /sys/kernel/sched_ext/root/ops
chrt --ext 0 sh -c 'grep ext.enabled /proc/self/sched; yes > /dev/null'
```

Ctrl-C stops the test task; Ctrl-C in the loader terminal detaches the scheduler.
If you get `Device or resource busy`, check whether a scheduler is already
running before starting another one.

More kernel sorcery: [sched_ext docs](https://docs.kernel.org/scheduler/sched-ext.html).
