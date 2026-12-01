#!/usr/bin/env python3
"""Poll one process's disk reads, page-ins and memory every few ms (no root needed for our own processes).

usage: iopoll.py <pid> <out.tsv> [interval_ms=20]
Columns: wall time (time.time()), bytes read from disk, bytes written, page-ins, physical footprint and the
system's free page count (sysctl vm.page_free_count; vm_stat before and after a run gives the rest).
Stops when the process exits.
"""
import ctypes
import ctypes.util
import os
import subprocess
import sys
import time

libproc = ctypes.CDLL("/usr/lib/libproc.dylib", use_errno=True)
libc = ctypes.CDLL(ctypes.util.find_library("c"), use_errno=True)


class RUsageV4(ctypes.Structure):
    _fields_ = [("ri_uuid", ctypes.c_uint8 * 16)] + [(n, ctypes.c_uint64) for n in (
        "ri_user_time", "ri_system_time", "ri_pkg_idle_wkups", "ri_interrupt_wkups", "ri_pageins", "ri_wired_size",
        "ri_resident_size", "ri_phys_footprint", "ri_proc_start_abstime", "ri_proc_exit_abstime",
        "ri_child_user_time", "ri_child_system_time", "ri_child_pkg_idle_wkups", "ri_child_interrupt_wkups",
        "ri_child_pageins", "ri_child_elapsed_abstime", "ri_diskio_bytesread", "ri_diskio_byteswritten",
        "ri_cpu_time_qos_default", "ri_cpu_time_qos_maintenance", "ri_cpu_time_qos_background",
        "ri_cpu_time_qos_utility", "ri_cpu_time_qos_legacy", "ri_cpu_time_qos_user_initiated",
        "ri_cpu_time_qos_user_interactive", "ri_billed_system_time", "ri_serviced_system_time",
        "ri_logical_writes", "ri_lifetime_max_phys_footprint", "ri_instructions", "ri_cycles",
        "ri_billed_energy", "ri_serviced_energy", "ri_interval_max_phys_footprint", "ri_runnable_time")]


def sysctl_int(name):
    v = ctypes.c_uint32()
    size = ctypes.c_size_t(4)
    libc.sysctlbyname(name.encode(), ctypes.byref(v), ctypes.byref(size), None, 0)
    return v.value


def main():
    pid, out = int(sys.argv[1]), sys.argv[2]
    interval = float(sys.argv[3]) / 1000 if len(sys.argv) > 3 else 0.02
    info = RUsageV4()
    with open(out, "w") as f:
        f.write("wall\tread\twritten\tpageins\tfootprint\tfree_pages\n")
        while True:
            if libproc.proc_pid_rusage(pid, 4, ctypes.byref(info)):
                break
            f.write(f"{time.time():.4f}\t{info.ri_diskio_bytesread}\t{info.ri_diskio_byteswritten}\t{info.ri_pageins}\t"
                    f"{info.ri_phys_footprint}\t{sysctl_int('vm.page_free_count')}\n")
            time.sleep(interval)


if __name__ == "__main__":
    main()
