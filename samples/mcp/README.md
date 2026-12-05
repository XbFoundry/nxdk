# Xbox MCP developer server

Download the sample bundle from the [latest XBDK release](https://github.com/XbFoundry/xbdk/releases/latest).
Follow the [sample launch instructions](../../README.md#run-samples) for your Xbox
or xemu, then select **mcp** in the launcher menu.
Hold **Start + Back + LT + RT + White + Black** together to return to the launcher.

To build a standalone copy, install the `cxxmcp`, `jitterentropy`, `lwip`, `openssl`,
and `sdl` Xbox packages, activate XBDK, and run `make -C samples/mcp`. The sample
uses C++17 and requires C++ exceptions. Launch the resulting `bin/default.xbe`
from a homebrew-capable Xbox dashboard or boot its XISO.

## Connect

1. Start the server. On the first run it generates a bearer token and saves a
   salted SHA-256 verifier to `E:\xbdk-mcp\token.txt` for later boots.
2. Press **X** on the gamepad to reveal the new token once. Copy it before
   pressing **X** again to dismiss it. Dismissing it or leaving the app makes
   the token unavailable for display.
3. Use the displayed URL, such as `http://192.168.1.20:8765/mcp`. Configure your
   MCP client for Streamable HTTP and set `Authorization` to `Bearer <token>`.

Hold **Y** for two seconds to replace a lost or exposed token. The new token
takes effect immediately. Press **X** to reveal it and update your client.
The server upgrades a legacy plaintext token file in place on startup and
continues to accept that token.

If the [CPU jitter source](../../pkgbuilds/jitterentropy/) is unavailable or
hasn't been validated on your system, generate a token and verifier on your
development computer with Python 3. Keep `token.txt` for your client. Transfer
`token-verifier.txt` to `E:\xbdk-mcp\token.txt` before starting the server.

```python
import base64
import hashlib
import secrets
from pathlib import Path

token = secrets.token_urlsafe(32)
salt = secrets.token_bytes(16)
digest = hashlib.sha256(salt + token.encode("ascii")).digest()
Path("token.txt").write_text(token + "\n", encoding="ascii")
verifier = base64.b64encode(salt + digest).decode("ascii")
Path("token-verifier.txt").write_text("sha256-v1:" + verifier + "\n", encoding="ascii")
```

The server uses the Xbox network settings when available and falls back to
DHCP when the settings cannot be read. Local MCP clients can connect directly
using Streamable HTTP with MCP `2026-07-28` discovery or a legacy Streamable
HTTP handshake. The Python deployment example is optional.
[MCP protocol versioning](https://modelcontextprotocol.io/specification/2026-07-28/basic/versioning)

For the Codex CLI, set `XBDK_MCP_TOKEN` in the environment you start Codex
from, then add the Xbox endpoint.

```sh
export XBDK_MCP_TOKEN="$(cat token.txt)"
codex mcp add xbox --url http://192.168.1.20:8765/mcp --bearer-token-env-var XBDK_MCP_TOKEN
```

For Claude Code, add the Xbox under its local Streamable HTTP MCP servers with
the same URL and bearer header.
[Codex MCP settings](https://developers.openai.com/codex/mcp)
[Claude Code MCP settings](https://code.claude.com/docs/en/mcp#option-1-add-a-remote-http-server)

Use a trusted development network. The connection carries the bearer token
and file contents over plain HTTP. Anyone who obtains the token can read the
exposed saves and launch a new XBE. Keep the port off the public internet. For xemu,
forward a local TCP port to guest port 8765 in
[xemu's NAT settings](https://xemu.app/docs/networking/) and use the numeric
loopback address and forwarded port in the client.

## Tools

| Tool | Behavior |
| --- | --- |
| `console_info` | Shows IPv4 address, uptime, free space on E: and chunk size. |
| `list_partitions` | Lists mounted hard-disk drive letters, their total and free bytes, and which are eligible for deployment. Unavailable sizes are returned as `null`. |
| `list_files` | Lists up to 32 entries under a named root. Omit `path` to list the root, then use `next_offset` for additional pages. |
| `directory_size` | Totals the logical bytes in a directory tree and counts its files and subdirectories. The byte total excludes filesystem allocation overhead. |
| `read_file` | Returns an 8 KiB binary chunk as base64. Start at offset zero and use `next_offset` until `eof`. |
| `tail_log` | Returns the last 8 KiB of a log under the `logs` root as text. |
| `upload_file` | Uploads binary chunks to a pending deployment. Supply the final file `size` and the current `offset` with each chunk. |
| `finish_install` | Marks a deployment ready after its XBE and assets have been uploaded. |
| `launch_app` | Requests launch of a ready deployment's `default.xbe`. The MCP endpoint goes offline when the title starts. |

The read roots are `apps` (`E:\xbdk-mcp\apps`), `logs` (`E:\xbdk-mcp\logs`),
`saves` (`E:\UDATA`), and `title_data` (`E:\TDATA`). Paths within roots use
forward slashes. Each component can contain up to 42 ASCII letters, digits,
spaces, dots, underscores, dashes, and parentheses. The server skips other
names when listing files. Games can write their own logs under `E:\xbdk-mcp\logs`
for inspection after returning to the developer server.

Use `partition` to select a mounted `E`, `F`, or `G` drive for `upload_file`,
`finish_install`, and `launch_app`. Pass the same partition for each step.
Deployments live under `xbdk-mcp\apps` on the selected partition. The server
creates that folder on the first upload. The `apps` root accepts the same
`partition` for listing, reading, and measuring files. These tools default
to E:. Logs, saves, and title data live on E:.

To measure an existing game outside the MCP deployment folder, call
`directory_size` with a mounted drive letter and a path relative to that
drive. For example, use `{"partition":"F","path":"Games/My Game"}`. Omit
`path` to measure the whole partition. This operation reads directory
metadata and returns only totals.

The console runs one XBE at a time. Relaunch the developer server from your
dashboard after testing a game. To inspect game state while the game runs,
embed [cxxmcp](../../pkgbuilds/cxxmcp/) and expose your own tools. This sample
uses cxxmcp for JSON-RPC and tool dispatch, with a Streamable HTTP listener
over lwIP.

## Boot directly to the server with Eject

On a console already running Rocky5's Xbox Softmodding Tool:

1. Copy the standalone server XBE from `samples/mcp/bin/default.xbe` to
   `E:\xbdk-mcp\default.xbe`.
2. In **NKPatcher Settings → Dashboard Settings → Dual Booting**, choose
   **Enable dual booting**.
3. Choose **Update Dualboot.settings**. Use Rocky5's **OpenDash
   Dualboot.settings** utility to set the alternate XBE to
   `E:\xbdk-mcp\default.xbe`.
4. Power off the Xbox. Press **Eject** to start the MCP server. Press **Power**
   on a later boot to start your normal dashboard.

[Rocky5 dual-boot instructions](https://github.com/Rocky5/Xbox-Softmodding-Tool#12-dual-booting)

With Cerbios, Eject selects its UDMA2 safe mode. For a separate boot shortcut,
configure a Dashloader controller-button entry to point at the server XBE.
[Cerbios boot modes](https://github.com/Cerbios/Cerbios-Xbox)
[Rocky5 Dashloader configuration](https://github.com/Rocky5/Dashloader)

## Deploy a build or download a save

The optional Python 3 client handles MCP discovery and binary chunking
without additional dependencies. Set `XBDK_MCP_ENDPOINT` to the Xbox IPv4
address and optional port before running the client. Run from the workspace
containing the token file, build directory, and download destination.

```sh
export XBDK_MCP_ENDPOINT=192.168.1.20:8765
python samples/mcp/client.py --token-file token.txt deploy test-build ./my-game/bin --partition F --launch
python samples/mcp/client.py --token-file token.txt download saves TITLE/SAVE/data.bin data.bin
```

Deploy a folder containing `default.xbe` and its assets. Retry an interrupted
upload with the same name and unchanged local folder. The server verifies
chunks it already received and appends the rest. Give each new build a new
deployment name. Use the dashboard to remove finished or abandoned deployments.
The client finalizes an install only after every file has transferred.
