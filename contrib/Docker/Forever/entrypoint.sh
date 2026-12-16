#!/bin/sh
set -eu

etc=/opt/trinitycore/etc
for dist in /opt/trinitycore/etc.dist/*.conf.dist; do
    conf="$etc/$(basename "$dist" .dist)"
    if [ ! -e "$conf" ]; then
        if ! cp "$dist" "$conf" 2>/dev/null; then
            echo "forevercore: $conf is missing and $etc is not writable for uid $(id -u)" >&2
            exit 1
        fi
        echo "forevercore: created $conf from $(basename "$dist")"
    fi
done

if [ -z "${TC_REALM_ALSO_ACCEPT_BUILDS+x}" ]; then
    TC_REALM_ALSO_ACCEPT_BUILDS=$(ls /opt/trinitycore/sql/custom/auth 2>/dev/null \
        | sed -n -E 's/.*_auth_classic_(7[0-9]{4})\.sql$/\1/p' | sort -run | paste -sd, -)
    export TC_REALM_ALSO_ACCEPT_BUILDS
fi

if [ -z "${TC_MMAP_ENABLE_PATH_FINDING+x}" ] && [ ! -d /opt/trinitycore/data/mmaps ]; then
    export TC_MMAP_ENABLE_PATH_FINDING=0
fi

case "${1:-}" in
    worldserver|bnetserver)
        server=$1
        shift
        exec "/opt/trinitycore/bin/$server" -c "$etc/$server.conf" "$@"
        ;;
esac

exec "$@"
