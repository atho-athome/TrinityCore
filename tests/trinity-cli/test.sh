#!/usr/bin/env bash
# Tests for ./trinity-cli. Run: tests/trinity-cli/test.sh
# Everything runs with --dry-run or against a temporary install folder; nothing is built, started or written to MySQL.
# shellcheck disable=SC2016  # single-quoted SQL and stand-in scripts are meant literally
set -u
exec </dev/null   # questions must never wait for input here

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
CLI="$ROOT/trinity-cli"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

# Every test runs with its own settings file and install folder, never the user's.
export TC_CONFIG="$TMP/settings.conf"
export INSTALL_DIR="$TMP/server"
export BUILD_DIR="$TMP/build"

PASS=0
FAIL=0

cli() { "$CLI" "$@" 2>&1; }

ok()   { PASS=$((PASS + 1)); printf '  ok   %s\n' "$1"; }
fail() { FAIL=$((FAIL + 1)); printf '  FAIL %s\n%s\n' "$1" "$2" | sed '3,$s/^/       /'; }

# expect_contains <name> <haystack> <needle>...
expect_contains() {
    local name="$1" out="$2"; shift 2
    local n
    for n in "$@"; do
        if [[ "$out" != *"$n"* ]]; then
            fail "$name" "missing: $n
--- output ---
$out"
            return
        fi
    done
    ok "$name"
}

expect_not_contains() {
    local name="$1" out="$2" n="$3"
    if [[ "$out" == *"$n"* ]]; then fail "$name" "unexpected: $n
--- output ---
$out"; else ok "$name"; fi
}

expect_status() {
    local name="$1" want="$2" got="$3"
    if [[ "$want" == "$got" ]]; then ok "$name"; else fail "$name" "exit status $got, wanted $want"; fi
}

# expect_true <name> <cmd...>: passes when the command succeeds
expect_true() {
    local name="$1"; shift
    if "$@" >/dev/null 2>&1; then ok "$name"; else fail "$name" "failed: $*"; fi
}

reset() { rm -rf "${TMP:?}"/*; }

echo "configure"
reset
out=$(cli --dry-run configure)
expect_contains "configures the source into the build folder with servers and static scripts" "$out" \
    "cmake -S $ROOT -B $BUILD_DIR" "-DSERVERS=1" "-DSCRIPTS=static" "-DTOOLS=0" "-DCMAKE_BUILD_TYPE=RelWithDebInfo" \
    "-DCMAKE_INSTALL_PREFIX=$INSTALL_DIR" "-DCONF_DIR=$INSTALL_DIR/etc"

reset
cli configure --dry-run >/dev/null 2>&1   # options after the command are not global options: must fail
expect_status "global options go before the command" 1 $?

reset
"$CLI" --dry-run configure --tools --release -DFOO=bar >/dev/null 2>&1   # dry-run never saves
out=$(cli --dry-run configure)
expect_contains "dry-run does not save options" "$out" "-DTOOLS=0" "-DCMAKE_BUILD_TYPE=RelWithDebInfo"

reset
JOBS=1 "$CLI" configure --tools --release -DFOO=bar >/dev/null 2>&1 || true   # saves, then cmake fails on the empty build dir: fine
out=$(cli --dry-run configure)
expect_contains "configure options are remembered for later runs" "$out" "-DTOOLS=1" "-DCMAKE_BUILD_TYPE=Release" "-DFOO=bar"

reset
"$CLI" configure -DFOO=1 >/dev/null 2>&1; "$CLI" configure -DFOO=2 >/dev/null 2>&1
out=$(cli --dry-run configure)
expect_contains "a repeated -D option replaces the saved one" "$out" "-DFOO=2"
expect_not_contains "the old value of a repeated -D option is gone" "$out" "-DFOO=1"

echo "build"
reset
out=$(JOBS=3 cli --dry-run build)
expect_contains "build compiles with the job count and installs into the server folder" "$out" \
    "cmake --build $BUILD_DIR --config RelWithDebInfo -j 3" "cmake --install $BUILD_DIR --config RelWithDebInfo"

# the install folder is built into the binaries (library path, config folder), so a build folder made for
# another folder must be configured again before building
reset; mkdir -p "$BUILD_DIR"
printf 'CMAKE_INSTALL_PREFIX:PATH=/somewhere/else\nCMAKE_GENERATOR:INTERNAL=Unix Makefiles\n' > "$BUILD_DIR/CMakeCache.txt"
out=$(JOBS=3 cli --dry-run build)
expect_contains "build configures again when the build folder was made for another install folder" "$out" \
    "-DCMAKE_INSTALL_PREFIX=$INSTALL_DIR" "cmake --build"
printf 'CMAKE_INSTALL_PREFIX:PATH=%s\n' "$INSTALL_DIR" > "$BUILD_DIR/CMakeCache.txt"
out=$(JOBS=3 cli --dry-run build)
expect_not_contains "build does not configure again when the install folder matches" "$out" "cmake -S"

reset
out=$(JOBS=3 cli --dry-run build worldserver)
expect_contains "build with targets builds only those" "$out" "cmake --build $BUILD_DIR --config RelWithDebInfo -j 3 --target worldserver"
expect_not_contains "build with targets does not install" "$out" "cmake --install"

echo "config"
# a fake install: the real .dist files, as "cmake --install" puts them
install_dist() {
    mkdir -p "$INSTALL_DIR/etc" "$INSTALL_DIR/bin"
    cp "$ROOT/src/server/worldserver/worldserver.conf.dist" "$ROOT/src/server/bnetserver/bnetserver.conf.dist" "$INSTALL_DIR/etc/"
}
key() { grep -E "^$2[[:space:]]*=" "$INSTALL_DIR/etc/$1" | tail -1; }
keys() { local f="$1" k; shift; for k in "$@"; do key "$f" "$k"; done; }

reset; install_dist
cli config >/dev/null
expect_contains "worldserver.conf has what the Classic client needs" \
    "$(keys worldserver.conf RealmID Network.SkipBuildAuthKeyCheck Network.EnterEncryptedModeRegionGroup Updates.EnableDatabases)" \
    "RealmID = 70" "Network.SkipBuildAuthKeyCheck = 1" "Network.EnterEncryptedModeRegionGroup = 8" "Updates.EnableDatabases = 15"
expect_contains "worldserver.conf points at the install and the source" \
    "$(keys worldserver.conf DataDir LogsDir SourceDirectory)" \
    "DataDir = \"$INSTALL_DIR/data\"" "LogsDir = \"$INSTALL_DIR/logs\"" "SourceDirectory = \"$ROOT\""
expect_contains "bnetserver.conf has the login names and the certificate" \
    "$(keys bnetserver.conf LoginREST.ExternalAddress CertificatesFile Realm.CfgContentSetID)" \
    "LoginREST.ExternalAddress = trinity.actual.battle.net" "CertificatesFile = \"./forever.cert.pem\"" "Realm.CfgContentSetID = 137"
builds=$(ls "$ROOT/sql/custom/auth" | sed -n -E 's/.*_auth_classic_(7[0-9]{4})\.sql$/\1/p' | sort -rn | paste -sd, -)
expect_contains "both servers let every released client build see and join the realm" \
    "$(key worldserver.conf Realm.AlsoAcceptBuilds; key bnetserver.conf Realm.AlsoAcceptBuilds)" \
    "Realm.AlsoAcceptBuilds = \"$builds\"" "70959,70938"
expect_contains "a local server only listens on this machine" "$(key worldserver.conf BindIP; key bnetserver.conf BindIP)" 'BindIP = "127.0.0.1"'
pass=$(grep '^DB_PASS=' "$TC_CONFIG" | cut -d= -f2)
if [[ ${#pass} -ge 16 ]]; then ok "a database password is generated and saved"; else fail "a database password is generated and saved" "DB_PASS='$pass'"; fi
expect_contains "the configs use the saved password" "$(key worldserver.conf WorldDatabaseInfo; key bnetserver.conf LoginDatabaseInfo)" \
    "WorldDatabaseInfo = \"127.0.0.1;3306;trinity;$pass;world\"" "LoginDatabaseInfo = \"127.0.0.1;3306;trinity;$pass;auth\""
perm=$(stat -c %a "$TC_CONFIG" "$INSTALL_DIR/etc/worldserver.conf" | sort -u)
expect_status "settings and configs are readable by the owner only" 600 "$perm"

cli config --public 203.0.113.7 >/dev/null
expect_status "config refuses to overwrite without -y" 1 $?
out=$(cli -y config --public 203.0.113.7)
expect_contains "a public server listens on all interfaces" "$(key worldserver.conf BindIP; key bnetserver.conf BindIP)" 'BindIP = "0.0.0.0"'
expect_true "the old config is kept as .bak" test -f "$INSTALL_DIR/etc/worldserver.conf.bak"
expect_contains "the public address is remembered" "$(cat "$TC_CONFIG")" "PUBLIC_IP=203.0.113.7"
expect_contains "config tells what else a public server needs" "$out" "203.0.113.7 trinity.actual.battle.net" "1119" "8081" "8085"

echo "portal name"
reset; install_dist
cli config --portal Friend-1.Actual.Battle.Net >/dev/null
expect_contains "config --portal sets the login name in bnetserver.conf" \
    "$(keys bnetserver.conf LoginREST.ExternalAddress LoginREST.LocalAddress)" \
    "LoginREST.ExternalAddress = friend-1.actual.battle.net" "LoginREST.LocalAddress = friend-1.actual.battle.net"
expect_contains "the portal name is remembered (lower case)" "$(cat "$TC_CONFIG")" "LOGIN_HOST=friend-1.actual.battle.net"
for bad in example.com actual.battle.net evil.actual.battle.net.example.com "a b.actual.battle.net" "x;rm.actual.battle.net"; do
    cli -y config --portal "$bad" >/dev/null
    expect_status "config --portal refuses '$bad'" 1 $?
done
expect_contains "a refused portal name leaves the saved one" "$(cat "$TC_CONFIG")" "LOGIN_HOST=friend-1.actual.battle.net"

out=$(cli --dry-run hosts 203.0.113.7)
expect_contains "hosts uses the portal name" "$out" "203.0.113.7 friend-1.actual.battle.net"
out=$(cli --dry-run setup --portal friend-2.actual.battle.net)
expect_contains "setup takes --portal" "$out" "portal friend-2.actual.battle.net"

echo "account sign-up"
reset; install_dist
cli config >/dev/null
expect_contains "sign-up is closed by default" "$(keys bnetserver.conf LoginREST.Registration.Enable LoginREST.Registration.InviteCode)" \
    "LoginREST.Registration.Enable = 0" 'LoginREST.Registration.InviteCode = ""'
cli -y config --signup on --invite "Forever 2026" >/dev/null
expect_contains "config --signup on --invite opens it with a code" \
    "$(keys bnetserver.conf LoginREST.Registration.Enable LoginREST.Registration.InviteCode)" \
    "LoginREST.Registration.Enable = 1" 'LoginREST.Registration.InviteCode = "Forever 2026"'
cli -y config >/dev/null
expect_contains "the sign-up setting is remembered" "$(keys bnetserver.conf LoginREST.Registration.Enable)" "LoginREST.Registration.Enable = 1"
cli -y config --invite "" --signup off >/dev/null
expect_contains "config --signup off closes it" "$(keys bnetserver.conf LoginREST.Registration.Enable LoginREST.Registration.InviteCode)" \
    "LoginREST.Registration.Enable = 0" 'LoginREST.Registration.InviteCode = ""'
cli -y config --signup maybe >/dev/null 2>&1
expect_status "config --signup refuses other values" 1 $?
cli -y config --invite 'a"b' >/dev/null 2>&1
expect_status "config --invite refuses a quote" 1 $?

reset; install_dist
DB_PREFIX=t1_ cli config >/dev/null
expect_contains "DB_PREFIX renames the databases" "$(key worldserver.conf CharacterDatabaseInfo)" ";t1_characters\""
expect_contains "folders and the database login given as environment variables are remembered" "$(cat "$TC_CONFIG")" \
    "DB_PREFIX=t1_" "INSTALL_DIR=$INSTALL_DIR"
JOBS=7 cli -y config >/dev/null
expect_not_contains "a one-off job count is not remembered" "$(cat "$TC_CONFIG")" "JOBS="

reset
cli config >/dev/null
expect_status "config without an install says to build first" 1 $?

echo "start / stop / status"
export SESSION_PREFIX="tctest$$"
reset; install_dist; cli config >/dev/null
out=$(cli --dry-run start world)
expect_contains "worldserver starts in a screen session from the bin folder with its config" "$out" \
    "screen" "$SESSION_PREFIX-worldserver" "$INSTALL_DIR/bin" "./worldserver -c $INSTALL_DIR/etc/worldserver.conf"

expect_contains "starting worldserver without client data warns" "$out" "./trinity-cli extract"

cli --dry-run start frob >/dev/null
expect_status "start with an unknown server name fails" 1 $?
cli stop frob >/dev/null
expect_status "stop with an unknown server name fails" 1 $?
mkdir -p "$INSTALL_DIR/run"; sleep 60 & echo $! > "$INSTALL_DIR/run/worldserver.pid"
expect_contains "a pid file of another program does not count as running" "$(cli status)" "worldserver  stopped"
kill %1 2>/dev/null; rm -f "$INSTALL_DIR/run/worldserver.pid"

out=$(cli --dry-run start bnet)
expect_contains "bnetserver does not start without the login certificate" "$out" "./trinity-cli cert"

cli --dry-run start gateway >/dev/null
expect_status "the gateway does not start without its config" 1 $?
touch "$INSTALL_DIR/etc/gateway.toml"
out=$(cli --dry-run start gateway)
expect_contains "the gateway starts in a screen session with its config as the argument" "$out" \
    "$SESSION_PREFIX-forevercore-gateway" "./forevercore-gateway $INSTALL_DIR/etc/gateway.toml"
out=$(cli --dry-run start)
if [[ "$out" != *forevercore-gateway* ]]; then ok "start all leaves out a gateway that is not installed"
else fail "start all leaves out a gateway that is not installed" "$out"; fi
rm -f "$INSTALL_DIR/etc/gateway.toml"

reset
cli start world >/dev/null
expect_status "start without config says what to do" 1 $?

if command -v screen >/dev/null; then
    reset; install_dist; cli config >/dev/null
    touch "$INSTALL_DIR/bin/forever.cert.pem" "$INSTALL_DIR/bin/forever.key.pem"
    # stand-ins: worldserver quits on "server shutdown" from its console, bnetserver on a signal
    printf '#!/bin/bash\npwd > started_in\nwhile read -r l; do [[ $l == "server shutdown"* ]] && exit 0; done\n' > "$INSTALL_DIR/bin/worldserver"
    printf '#!/bin/bash\nsleep 300\n' > "$INSTALL_DIR/bin/bnetserver"
    printf '#!/bin/bash\necho "$@" > ../gateway_args\nsleep 300\n' > "$INSTALL_DIR/bin/forevercore-gateway"
    touch "$INSTALL_DIR/etc/gateway.toml"
    chmod +x "$INSTALL_DIR/bin/worldserver" "$INSTALL_DIR/bin/bnetserver" "$INSTALL_DIR/bin/forevercore-gateway"

    cli start >/dev/null
    sleep 1
    out=$(cli status)
    expect_contains "status shows both servers running after start" "$out" "worldserver  running" "bnetserver   running"
    expect_contains "start all also starts an installed gateway" "$out" "forevercore-gateway running"
    expect_contains "the gateway gets its config" "$(cat "$INSTALL_DIR/gateway_args" 2>/dev/null)" "$INSTALL_DIR/etc/gateway.toml"
    expect_contains "the server runs in its bin folder" "$(cat "$INSTALL_DIR/bin/started_in" 2>/dev/null)" "$INSTALL_DIR/bin"
    out=$(cli start world)
    expect_contains "starting a running server only says so" "$out" "already running"

    cli stop >/dev/null
    out=$(cli status)
    expect_contains "stop stops both" "$out" "worldserver  stopped" "bnetserver   stopped" "forevercore-gateway stopped"
    expect_true "no screen sessions are left behind" bash -c "! screen -ls | grep -q '$SESSION_PREFIX-'"
    screen -ls 2>/dev/null | grep -o "[0-9]*\.$SESSION_PREFIX-[a-z]*" | xargs -r -I{} screen -S {} -X quit
else
    echo "  skip (screen not installed)"
fi

echo "db"
reset; install_dist; cli config >/dev/null
pass=$(grep '^DB_PASS=' "$TC_CONFIG" | cut -d= -f2)
out=$(MYSQL_ADMIN="mysql -uroot" DB_PREFIX=t1_ cli --dry-run db init)
expect_contains "db init creates the user and the four databases as the MySQL admin" "$out" \
    "mysql -uroot" "CREATE USER IF NOT EXISTS 'trinity'@'localhost' IDENTIFIED BY '********'" \
    'CREATE DATABASE IF NOT EXISTS `t1_auth`' 'CREATE DATABASE IF NOT EXISTS `t1_world`' \
    'CREATE DATABASE IF NOT EXISTS `t1_characters`' 'CREATE DATABASE IF NOT EXISTS `t1_hotfixes`' \
    'GRANT ALL PRIVILEGES ON `t1_world`.* TO '"'trinity'@'localhost'"

expect_not_contains "db init does not show the password" "$out" "$pass"
expect_not_contains "db init never changes the password of an existing MySQL user" "$out" "ALTER USER"

out=$(cli --dry-run db download)
expect_contains "db download fetches and unpacks the release into the bin folder" "$out" \
    "TDB_full_forever_2026_10_14.7z" "7z x" "$INSTALL_DIR/bin"
touch "$INSTALL_DIR/bin/TDB_full_world_forever_2026_10_14.sql" "$INSTALL_DIR/bin/TDB_full_hotfixes_forever_2026_10_14.sql"
out=$(cli --dry-run db download)
expect_contains "db download skips files that are there" "$out" "already"
expect_not_contains "db download does not fetch again" "$out" "curl"

out=$(PUBLIC_IP=203.0.113.7 cli --dry-run db update)
expect_contains "db update runs worldserver -u in the bin folder" "$out" "(cd $INSTALL_DIR/bin) ./worldserver -c $INSTALL_DIR/etc/worldserver.conf -u"
expect_contains "db update points the realm at the public address" "$out" "UPDATE realmlist SET address='203.0.113.7'" "WHERE id=70"

echo "cert"
if command -v openssl >/dev/null; then
    reset; mkdir -p "$INSTALL_DIR/bin"
    cli cert >/dev/null
    c="$INSTALL_DIR/certs"
    expect_true "the login certificate is signed by the new root CA" \
        openssl verify -CAfile "$c/forever_root_ca.crt" "$INSTALL_DIR/bin/forever.cert.pem"
    expect_contains "the certificate is for the login host name" \
        "$(openssl x509 -in "$INSTALL_DIR/bin/forever.cert.pem" -noout -ext subjectAltName 2>&1)" "DNS:trinity.actual.battle.net"
    expect_contains "the root CA may only sign actual.battle.net names" \
        "$(openssl x509 -in "$c/forever_root_ca.crt" -noout -text 2>&1)" "Permitted:" "DNS:actual.battle.net"
    expect_status "the private keys are readable by the owner only" 600 "$(stat -c %a "$INSTALL_DIR/bin/forever.key.pem" "$c/forever_root_ca.key" | sort -u)"
    before=$(openssl x509 -in "$c/forever_root_ca.crt" -noout -fingerprint)
    cli cert >/dev/null
    expect_status "cert does not replace an existing certificate" 1 $?
    cli -y cert >/dev/null
    expect_contains "a new login certificate keeps the root CA players already trust" \
        "$(openssl x509 -in "$c/forever_root_ca.crt" -noout -fingerprint)" "$before"
    expect_contains "the root CA has a name of its own (several servers' CAs can be trusted side by side)" \
        "$(openssl x509 -in "$c/forever_root_ca.crt" -noout -subject 2>&1)" "CN=ForeverCore root CA $(hostname -s)" "OU=trinity.actual.battle.net"
    expect_not_contains "the login certificate is only for the portal name" \
        "$(openssl x509 -in "$INSTALL_DIR/bin/forever.cert.pem" -noout -ext subjectAltName 2>&1)" "*.actual.battle.net"

    reset; install_dist
    cli config --portal friend.actual.battle.net >/dev/null
    cli cert >/dev/null
    expect_contains "cert follows the portal name" \
        "$(openssl x509 -in "$INSTALL_DIR/bin/forever.cert.pem" -noout -ext subjectAltName 2>&1)" "DNS:friend.actual.battle.net"
    out=$(cli doctor)
    expect_contains "doctor: certificate and bnetserver.conf match the portal" "$out" \
        "ok       certificate is for the portal friend.actual.battle.net" "ok       bnetserver.conf sends players to friend.actual.battle.net"
    cli -y config --portal other.actual.battle.net >/dev/null
    out=$(cli doctor)
    expect_contains "doctor notices a certificate for another portal" "$out" "missing  certificate is for the portal other.actual.battle.net -> ./trinity-cli -y cert"

    reset; install_dist
    cli -y config --public 203.0.113.7 --portal friend.actual.battle.net >/dev/null
    cli cert >/dev/null
    out=$(cli launcher)
    expect_contains "launcher lists what the Add server window asks for" "$out" \
        "Address        203.0.113.7" "Portal         friend.actual.battle.net" "Region group   8" \
        "Public key     02596F0D0C061A8B30745988FD72C59E29EC367FB0F341F28E0F08D037BAFC69" \
        "login          1119" "login web      8081" "world          8085" \
        "SHA-256        $(openssl x509 -in "$INSTALL_DIR/certs/forever_root_ca.crt" -noout -fingerprint -sha256 | sed 's/^.*=//')" \
        "203.0.113.7 friend.actual.battle.net"
    expect_not_contains "launcher has no warnings for a complete setup" "$out" "warning"
else
    echo "  skip (openssl not installed)"
fi

echo "account / extract / hosts"
reset; install_dist; cli config >/dev/null
out=$(cli --dry-run account create me@example.com secret 3)
expect_contains "account create uses worldserver --create-account" "$out" \
    "./worldserver -c $INSTALL_DIR/etc/worldserver.conf --create-account me@example.com --account-password secret --account-gm-level 3"
out=$(cli --dry-run extract "/games/World of Warcraft")
expect_contains "extract runs the extractor script on the client into the bin folder" "$out" \
    "tools/extract_client_data.sh --client-path /games/World of Warcraft --output-path $INSTALL_DIR/bin --skip-mmaps"
cli --dry-run hosts "1.2.3.4'; touch /tmp/x; '" >/dev/null
expect_status "hosts only takes an address" 1 $?
out=$(cli --dry-run hosts 203.0.113.7)
expect_contains "hosts adds the login host name" "$out" "203.0.113.7 trinity.actual.battle.net" "/etc/hosts"

echo "setup"
reset
out=$(cli --dry-run setup --public 203.0.113.7)
steps='Configuring|Building|Installing|Creating the MySQL|Getting the Forever|Writing|Making the|Importing'
order=$(printf '%s\n' "$out" | grep -oE "^==> ($steps)" | sed 's/^==> //' | tr '\n' ',')
expect_contains "setup runs every step in order" "$order" "Configuring,Building,Installing,Creating the MySQL,Getting the Forever,Writing,Making the,Importing,"
expect_contains "setup ends with the next steps" "$out" "./trinity-cli extract" "./trinity-cli start"

echo "usage"
cli frobnicate >/dev/null
expect_status "unknown command exits with 2" 2 $?
out=$(cli help)
expect_contains "help lists the main commands" "$out" "setup" "build" "start" "stop" "status" "console" "doctor" "launcher" "--portal"

echo
printf '%d passed, %d failed\n' "$PASS" "$FAIL"
[[ $FAIL -eq 0 ]]
