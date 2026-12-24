#!/bin/bash
set -eu
cd "$(dirname "$0")"
echo "这个窗口只读取输入设备使用状态，不会主动使用麦克风。"
echo "关闭系统声音输入页面，打开再关闭 AI 收音，正常应看到 0 → 1 → 0。多个读者时数字会更大。"
SM_DATA="$HOME/Library/Application Support/ShuangMai" ./ShuangMai13 --probe
