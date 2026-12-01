#!/bin/bash
# VM runtime check: start each built sample under Xvfb for a few seconds.
# Exit 124 from timeout(1) means the GLUT main loop was still running = OK.
B=${1:-build}
mkdir -p /tmp/rb/runlogs
Xvfb :98 -screen 0 1024x768x24 >/tmp/rb/xvfb.log 2>&1 &
XVFB_PID=$!
sleep 1
export DISPLAY=:98
for exe in $(cat samples.txt); do
  timeout -s TERM 3 "$B/$exe" >/tmp/rb/runlogs/$exe.log 2>&1
  rc=$?
  if [ $rc -eq 124 ]; then echo "$exe SURVIVED"; else echo "$exe EXITED rc=$rc"; fi
done
kill $XVFB_PID 2>/dev/null
