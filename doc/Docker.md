# Running ForeverCore from prebuilt images

Back to the [README](../README.md). This runs bnetserver, worldserver and MySQL with Docker Compose from images that
GitHub Actions builds, so the server itself compiles nothing. Linux x86-64 only.

## What gets built

`.github/workflows/release.yml` runs on every push to `forever` and on every `v*` tag:

| Output | Where | From `forever` | From tag `v1.2.3` |
|---|---|---|---|
| Docker image (worldserver, bnetserver, tools, `mysql` client, SQL updates) | `ghcr.io/atho-athome/forevercore` | `latest`, `<commit sha>` | `1.2.3`, `1.2`, `<commit sha>` |
| Release tarball (`trinitycore/{bin,etc,sql}`) | GitHub Release | `forever-latest` (pre-release, replaced on every push): `forevercore-forever-linux-x64.tar.gz` | `v1.2.3`: `forevercore-v1.2.3-linux-x64.tar.gz` |

Every tarball has a `.sha256` next to it. The binaries in it are built on Ubuntu 26.04 and need that release's
libraries (Boost, OpenSSL, MySQL client); on anything else use the image. Their compiled-in config folder is
`/opt/trinitycore/etc`, so either unpack to `/opt` or start them with `-c path/to/worldserver.conf`.

Maps, vmaps, mmaps, dbc, gt and cameras are **not** in the image. They come from your client (see
[ForeverSetup.md](ForeverSetup.md#building-from-source), "Game data") and are mounted from the host.

## Setting up a server

Needs Docker with the compose plugin, the files from `contrib/Docker/Forever` and about 6 GB of RAM.

```
sudo mkdir -p /opt/forevercore && sudo chown "$USER" /opt/forevercore
cp -r contrib/Docker/Forever/. /opt/forevercore/
cd /opt/forevercore
cp .env.example .env            # set both passwords and PUBLIC_ADDRESS
mkdir -p etc logs data tdb
sudo chown 10001:10001 etc logs # the servers run as uid 10001
```

Then fill the folders:

- `data/`: `dbc`, `gt`, `maps`, `vmaps`, `cameras` and, if you have them, `mmaps`. Another folder works too: set
  `DATA_DIR` in `.env`. Without `mmaps` path finding is switched off.
- `tdb/`: `TDB_full_world_forever_2026_10_14.sql` and `TDB_full_hotfixes_forever_2026_10_14.sql` from the
  [forever-tdb-2026-10-14](https://github.com/Karrz1/TrinityCore/releases/tag/forever-tdb-2026-10-14) release. Only
  needed for the first start, which creates the databases from them.
- `etc/forever.cert.pem` and `etc/forever.key.pem`: the login certificate for the portal name (`PORTAL_NAME`, default
  `trinity.actual.battle.net`), chain first. With your own root CA, as `./trinity-cli cert` does it:

  ```
  portal=trinity.actual.battle.net
  openssl req -x509 -newkey rsa:4096 -sha256 -days 3650 -nodes -subj "/O=ForeverCore/CN=ForeverCore root CA $(hostname -s)" \
      -keyout forever_root_ca.key -out forever_root_ca.crt \
      -addext "basicConstraints=critical,CA:TRUE" -addext "keyUsage=critical,keyCertSign,cRLSign" \
      -addext "nameConstraints=critical,permitted;DNS:actual.battle.net"
  printf '%s\n' basicConstraints=CA:FALSE keyUsage=critical,digitalSignature,keyEncipherment \
      extendedKeyUsage=serverAuth "subjectAltName=DNS:$portal" > ext.cnf
  openssl req -newkey rsa:2048 -nodes -subj "/CN=$portal" -keyout server.key -out server.csr
  openssl x509 -req -in server.csr -CA forever_root_ca.crt -CAkey forever_root_ca.key -CAcreateserial \
      -days 825 -sha256 -extfile ext.cnf -out server.crt
  cat server.crt forever_root_ca.crt > etc/forever.cert.pem
  install -m 600 server.key etc/forever.key.pem
  sudo chown 10001:10001 etc/forever.*.pem
  ```

  Keep `forever_root_ca.key` off the server's shared folders and never hand it out; players import
  `forever_root_ca.crt` as a trusted root.

Start:

```
docker compose pull
docker compose up -d
docker compose logs -f worldserver
```

On the first start worldserver copies `worldserver.conf` and `bnetserver.conf` into `etc/`, creates the four
databases from `tdb/` and applies all updates. That takes a while; bnetserver waits until worldserver accepts
connections. Then point the realm at the public address and create an account:

```
docker compose exec mysql sh -c 'mysql -uroot -p"$MYSQL_ROOT_PASSWORD" auth \
    -e "UPDATE realmlist SET address=\"203.0.113.10\" WHERE id=70"'
docker compose restart worldserver
```

Create accounts with TrinityAdmin, or let players sign up in the launcher (`SIGNUP=1` in `.env`).

Players need the hosts line `<PUBLIC_ADDRESS> <PORTAL_NAME>` and the root CA, as described in
[ForeverSetup.md](ForeverSetup.md#hosting-for-other-players). Open TCP 1119, 8081, 8085 (and 8086 if instances run
apart); keep 3306, 8095 and 8096 closed.

## Configuration

The settings the Forever client needs (realm 70, `Expansion = 0`, region group 8, content set 137, super district 2,
the accepted client builds) are set as environment variables in `docker-compose.yml`, as are the database
connections, so the copied `.conf` files work unchanged. Every other key can be changed in `etc/*.conf` or with an
environment variable: `TC_` plus the key in upper snake case (`Rate.XP.Kill` becomes `TC_RATE_XP_KILL`). An
environment variable wins over the file.

| `.env` | Meaning |
|---|---|
| `FOREVERCORE_TAG` | image tag, `latest` or a version like `1.2.3` |
| `MYSQL_ROOT_PASSWORD`, `MYSQL_TRINITY_PASSWORD` | set before the first start; the init script creates the user `trinity` and the four databases |
| `PUBLIC_ADDRESS` | the server's public IP; bnetserver resolves `PORTAL_NAME` to it |
| `PORTAL_NAME` | the login host name, must match the certificate |
| `DATA_DIR` | folder with the client data |
| `WORLD_BIND`, `BNET_BIND` | host address the game ports listen on |
| `ADMIN_BIND` | host address of the Admin API ports 8095 (world) and 8096 (bnet), e.g. a WireGuard address for TrinityAdmin |
| `MYSQL_BIND`, `MYSQL_PORT` | where MySQL is reachable from the host (default `127.0.0.1:3306`) |

## TrinityAdmin

TrinityAdmin reaches the Admin API on `ADMIN_BIND` (8095, 8096) and reads the databases through `MYSQL_BIND`; set both
to the WireGuard address the panel uses. Its database users (`admin_ro`, `admin_tickets`, `admin_shop`) need
`IDENTIFIED WITH mysql_native_password`, because the panel talks to MySQL without TLS; the MySQL here runs with
`--mysql-native-password=ON` for that.

## Updating

```
cd /opt/forevercore
docker compose pull
docker compose up -d
docker image prune -f
```

worldserver applies new database updates on start. To stay on a version, set `FOREVERCORE_TAG=1.2.3`; to go back,
set the previous tag and run `docker compose up -d` again (database updates are not rolled back).

## Building the image yourself

```
docker build -f contrib/Docker/Forever/Dockerfile --target runtime -t forevercore .
docker build -f contrib/Docker/Forever/Dockerfile --target dist --output type=local,dest=dist .
```

The second command writes the release tarball to `dist/`. `--build-arg BUILD_JOBS=4` limits the compiler jobs.
