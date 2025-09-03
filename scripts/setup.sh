#!/bin/bash

# 定义一些路径
cwd=$( cd -- "$( dirname -- "${BASH_SOURCE[0]:-$0}" )" &> /dev/null && pwd )
ps -ef | grep AliRtcCoreService | grep -v grep | awk '{print $2}' | xargs --no-run-if-empty kill -9

export LD_LIBRARY_PATH=/usr/lib/x86_64-linux-gnu/nss/:$LD_LIBRARY_PATH
sudo chmod 666 /dev/hidraw*
export UI_LOG_LEVEL=DEBUG
export MANAGE_LOG_LEVEL=DEBUG
./RasClientView --no-sandbox > run.log 2>&1