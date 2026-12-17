#!/bin/sh
set -eu

# Both ends of the virtual link live inside the private network namespace.
exec unshare --map-current-user --net --keep-caps /bin/sh -eu -c '
    ip link set lo up
    ip link add rtcmdns0 type veth peer name rtcmdns1
    ip addr add 192.0.2.10/24 dev rtcmdns0
    ip link set rtcmdns0 up
    ip link set rtcmdns1 up
    ip route add 224.0.0.0/4 dev rtcmdns0
    ip route add default dev rtcmdns0
    exec setpriv --inh-caps=-all --ambient-caps=-all -- "$@"
' sh "$@"
