#!/bin/bash
# Local launcher. No downloads, network requests or access to health files.
set -e
cd "$(dirname "$0")"
if ! /usr/bin/xcode-select -p >/dev/null 2>&1; then
    printf '请先在“终端”运行 xcode-select --install。安装完成后再打开本文件。\n'
    exit 1
fi
printf '正在构建 Apple 健身年度报告…\n'
/usr/bin/make app
/usr/bin/open build/AppleFitnessYear.app
