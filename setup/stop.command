#!/bin/bash
set -eu
dir="$HOME/Library/Application Support/ShuangMai/1.2"
agent="$HOME/Library/LaunchAgents/local.shuangmai.v12.plist"
[[ -f "$dir/job.plist" ]] && cmp -s "$dir/job.plist" "$agent" || { echo "未找到匹配的首次安装登录项，未改动。";exit 1; }
launchctl bootout "gui/$(id -u)/local.shuangmai.v12" 2>/dev/null || true
mv "$agent" "$dir/disabled-$(date +%s).plist"
echo "双麦已停用，文件和驱动保留。请在声音设置中选回之前的输入。"
