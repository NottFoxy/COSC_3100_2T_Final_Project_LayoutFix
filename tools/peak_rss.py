"""Linux: python3 tools/peak_rss.py ./layoutfix. Each case runs in a fresh child."""
import os
import subprocess
import sys

if sys.platform != "linux" or len(sys.argv) != 2:
    sys.exit("Usage on Linux: python3 tools/peak_rss.py PATH_TO_LAYOUTFIX")
for case in ("dataset", "hash", "trie", "radix"):
    with subprocess.Popen([sys.argv[1], "--memory-case", case], stdout=subprocess.DEVNULL) as proc:
        _, status, usage = os.wait4(proc.pid, 0)
        proc.returncode = os.waitstatus_to_exitcode(status)
        if proc.returncode:
            sys.exit(proc.returncode)
    print(f"{case:8} peak process RSS = {usage.ru_maxrss / 1024:.2f} MiB")
