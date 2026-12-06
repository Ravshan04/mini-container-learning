set -eu

cg=$(cut -d: -f3 /proc/self/cgroup)
base="/sys/fs/cgroup${cg}"

mkdir "$base/manager"
printf '%s\n' "$$" > "$base/manager/cgroup.procs"
printf '+memory +pids\n' > "$base/cgroup.subtree_control"

mkdir "$base/box"
printf '67108864\n' > "$base/box/memory.max"
printf '16\n' > "$base/box/pids.max"

echo "memory.max:"
cat "$base/box/memory.max"
echo "pids.max:"
cat "$base/box/pids.max"

sleep 5 &
child=$!
printf '%s\n' "$child" > "$base/box/cgroup.procs"
echo "box cgroup.procs:"
cat "$base/box/cgroup.procs"
wait "$child"
