#!/bin/bash
dir="$HOME/Library/Application Support/ShuangMai"
echo "双麦 1.3 · 只看状态，不录音。关闭窗口不影响后台。"
ifconfig | awk '/^[a-zA-Z0-9]+:/ {n=$1} /inet / && $2 ~ /^(10\.|192\.168\.|172\.(1[6-9]|2[0-9]|3[01])\.)/ {print n,$2}'
while launchctl print "gui/$(id -u)/local.shuangmai.v13" 2>/dev/null | grep -q 'state = running';do
 cat "$dir/status13.txt"
 sleep 1
done
echo "1.3 当前未运行。"
tail -n 5 "$dir/1.3/error.log" 2>/dev/null || true
