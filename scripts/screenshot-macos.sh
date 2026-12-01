#!/bin/zsh
mkdir -p ~/redbook-shots/raw2
cd ~/redbook-glut-cmake/build || exit 1
for name in $(cat ~/redbook-glut-cmake/samples.txt); do
  ./$name >/dev/null 2>&1 &
  pid=$!
  sleep 2
  wid=$(swift ~/redbook-glut-cmake/winid.swift $name 2>/dev/null | head -1)
  if [ -n "$wid" ]; then /usr/sbin/screencapture -x -o -l $wid ~/redbook-shots/raw2/$name.png 2>/dev/null; fi
  kill $pid 2>/dev/null; wait $pid 2>/dev/null
  echo "$name wid=$wid" >> ~/redbook-shots/progress2.txt
done
echo ALLDONE >> ~/redbook-shots/progress2.txt
