#!/bin/bash
set -eu
dir="$HOME/Library/Application Support/ShuangMai/1.3"
agent="$HOME/Library/LaunchAgents/local.shuangmai.v13.plist"
[[ -f "$agent" ]] && /usr/libexec/PlistBuddy -c "Print :ProgramArguments:0" "$agent" | grep -Fqx "$dir/ShuangMai13" || { echo "未找到匹配的双麦登录项，未改动。";exit 1; }
launchctl bootout "gui/$(id -u)/local.shuangmai.v13" 2>/dev/null || true
mv "$agent" "$dir/disabled-$(date +%s).plist"
echo "双麦已停用，文件和驱动保留。请在声音设置中选回之前的输入。"
