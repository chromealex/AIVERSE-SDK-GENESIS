mount --bind /root/ct/fix /home/claude/aiverse-sdk-genesis; . /root/ct/emsdk/emsdk_env.sh >/dev/null 2>&1
export BUILD_ROOT=/root/ct/web AIVERSE_ROOT=/root/ct/aiverse JOBS=2; nice -n 5 bash /home/claude/aiverse-sdk-genesis/examples/world/build.sh /root/ct/page8; echo "exit $?"
