#!/bin/bash
cd ~/cs352-2d-graphics || exit 1
source .venv/bin/activate
pkill -f Xvfb 2>/dev/null; pkill -f x11vnc 2>/dev/null; pkill -f websockify 2>/dev/null
Xvfb :1 -screen 0 1450x850x24 &
sleep 1
x11vnc -display :1 -nopw -forever -shared -rfbport 5900 -bg -o /tmp/x11vnc.log
websockify --web=/usr/share/novnc/ 8080 localhost:5900 > /tmp/novnc.log 2>&1 &
sleep 1
DISPLAY=:1 python3 main.py
