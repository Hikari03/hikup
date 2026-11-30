# ![](docs-include/logo.svg) 

[![wakatime](https://wakatime.com/badge/user/d150384a-c51c-4144-8898-22213a8a0f55/project/99adba71-871b-4afe-af2c-5039c8030cc8.svg)](https://wakatime.com/badge/user/d150384a-c51c-4144-8898-22213a8a0f55/project/99adba71-871b-4afe-af2c-5039c8030cc8)



## File Sharing Made Easy

- **File Management**: Effortlessly upload, download, and remove files with just one command.
- **Secure Transfer**: All data transfers between the client and server are encrypted using QUIC to ensure data integrity and privacy. (man-in-the-middle attack not possible with installed certificates)
- **Optional End-to-End Encryption**: Add `e` to the command (`eup`/`edown`) to encrypt files on the client before upload. The server only ever stores ciphertext (AES-256-GCM); the key is printed after upload and shared out-of-band.
- **File Sharing in Three Simple Steps**:
    1. Upload the desired file to the server and receive a unique hash and HTTP link.
    2. Share the generated hash or link with designated recipients.
    3. Recipients can use the hash to download the file directly from the server using the `hikup` command or with HTTP.

- **Redundant servers**: Sync between servers easily.

### **How does it look? see [Screenshots](#Screenshots)**

> [!NOTE]
> If you append `?view=yes` to the HTTP link, you can view the file directly in the browser.

### Client Commands
- `hikup`: Display help information about the commands.
- `hikup up <file> <server-address>[:port]`: Upload a file.
- `hikup down <hash> <server-address>[:port] [destination]`: Download a file; `destination` is an optional directory (keeps the server-side name) or file path, defaulting to the current directory.
- `hikup info <hash> <server-address>[:port]`: Show file metadata (name, size, upload date) without downloading it.
- `hikup fetch <url> <user> <pass> <server-address>[:port]`: The server itself fetches the URL (http/https, redirects followed) and stores it like an upload; prints the hash and link. Requires the same credentials as `ls`. Shows live progress of the server-side fetch. The stored name is what the remote suggests — the `Content-Disposition` header when present, otherwise the final URL path after redirects. Targets in private address ranges are refused.
- `hikup fetch-cert <server-address>[:port]`: Download the server's certificate into the trust store (`~/.config/hikup/trusted-certs`) and show its subject, issuer, validity and SHA-256 fingerprint — compare the fingerprint with the server owner out of band, then use the `v`-prefixed commands to verify. Re-running with the same certificate is a no-op; a changed certificate is rejected until the existing pin is deleted. With `v` (`vfetch-cert`) the connection itself is verified against the store first.
- `hikup rm <hash> <server-address>[:port]`: Remove a file.
- `hikup ls <user> <pass> <server-address>[:port]`: List all files (requires authentication).
- add `q` into first argument for quiet run: like qup, qdown, ...
- add `v` to force TLS to verify server certificate
- add `e` for end-to-end encryption (only for `up` and `down`):
    - `hikup eup <file> <server-address>[:port]`: encrypt locally with a fresh key, upload only ciphertext, print hash and key
    - `hikup edown <hash>#<key> <server-address>[:port]`: download the ciphertext and decrypt it locally

> [!NOTE]
> With end-to-end encryption the server (and its HTTP link) only serves ciphertext; the file name and size remain visible to the server. Without the key the file cannot be decrypted.

> [!NOTE]
> If the `HIKUP_PROGRESS` environment variable is set, `hikup up` additionally prints one machine-readable `PROGRESS <sent> <total>` line per chunk to stdout while uploading (used by the GNOME extension).

> [!NOTE]
> When an operation with more files at once is desired, pipe space or new-line separated list of files/hashes into program and in arguments enter `-` in the normal place.
> For example: `echo "file1 file2" | hikup up - hikup.example.org`

## Dependencies
### Shared
- `cmake`, `OpenSSL`, `g++` with c++23 support

### Server
- `docker`, `docker-compose` (optional)

## Client
### Build
```bash
git clone https://github.com/Hikari03/hikup.git && \
cd hikup && \
cmake -B build -S . && \
cmake --build build --target hikup -j $(nproc)
```

### Usage
*in hikup/build*
```bash
./hikup # for help
```
## Server

### Settings
- All available runtime settings are in `settings/settings.toml` with descriptions.

### Certificate use
- All certificates are stored in `auth/`
- Expected name for chain certificate is `server_fullchain.pem` and for private key `server_key.pem`.
- When no certificate or key is present, server will generate its own CA and certificate.
- If this happens, the hostname declared in settings will be used. You will also need to add the `ca_cert.pem` as your trusted CA.
- Client trust anchors are searched in this order, first existing wins: `$HIKUP_TRUSTED_CERTS` (a file or directory), `~/.config/hikup/trusted-certs`, `trusted-certs` under the configured data dir (created by `make install` — `/usr/local/share/hikup/trusted-certs` for the default prefix, `/usr/share/hikup/trusted-certs` with `-DCMAKE_INSTALL_PREFIX=/usr`), and finally `./trusted-certs` — which prints a warning when verifying (`v` commands), since a trust store that depends on the working directory is easy to plant. A certificate that fails to load aborts the connection instead of being silently skipped.

### Sync
- Sync files between servers in declared periods.
- To use this, add target in settings in `[syncTargets]` section.
- If certificate verify is desired and custom CA certificate was used, place it into `trusted-certs/` directory.
- Targets with `tlsCertVerify = true` that are not yet anchored are pinned automatically on first contact (trust on first use): the sync connects once unverified, stores the certificate the target presents as `trusted-certs/<host>[-<port>].pem`, then reconnects and verifies against it. Only a missing trust anchor triggers pinning — other verification failures (expired certificate, hostname mismatch) are reported as errors and never pinned, and a pin that turns out not to fix the failure is rolled back. A pinned certificate is never replaced automatically — if the target later presents a different one, the sync fails until the old pin is deleted manually. 

> [!WARNING]
>**The declared target will be the master in one case**: if you uploaded a removed file and that removal synced. Which means if you again upload this file on non-master, your master will remove it on the next sync.

### Default Ports
- **Hikup protocol**: 6998/udp (default)
  - Can be changed in `settings/settings.toml`
- **HTTP protocol**: 6997 (default)
  - Can be changed in `settings/settings.toml`

> [!NOTE]
> When using docker, external ports can be mapped in `docker-compose.yaml`

### Use Docker
#### With scripts
You can get the `docker-update-start.sh`, `docker-attach.sh` and `docker-shutdown.sh`.
With them, you can control the server with ease.
- `docker-update-start.sh` will automatically update the image if needed and start the server
- `docker-attach.sh` will attach you to server console. When you want to exit console, use `CTRL + P, CTRL + Q`.
- `docker-shutdown.sh` will shutdown the container

#### Manually
- download the docker-compose.yml
- `docker compose up -d` or `docker-compose up -d`
- to control the server use `docker attach hikup-server`
- `docker compose down` or `docker-compose down`

### From Source
#### Build
``` bash
git clone https://github.com/Hikari03/hikup.git && \
cd hikup && \
cmake -B build -S . && \
cmake --build build --target hikup-server -j $(nproc)
```
#### Usage:
*in hikup/build*

- once started type `q` to stop the server
``` bash
./hikup-server
```

## Static builds
Use `*-static`flavours of scripts for this. Ensure that you have static library of OpenSSL.

# Screenshots
## `hikup ls`
![](docs-include/ls.png)

## `hikup up`
![](docs-include/up.png)

## `hikup down`
![](docs-include/down.png)

## `hikup up -` batch upload
![](docs-include/batch-up.png)

## View in browser
![](docs-include/browser-view.png)

## List all files (You need to login using admin credentials)
![](docs-include/browser-ls.png)

# Acknowledgements
- [openssl](https://github.com/openssl/openssl) for encryption
- [mongoose](https://github.com/cesanta/mongoose) for web server
- [toml++](https://github.com/marzer/tomlplusplus) for config parsing
