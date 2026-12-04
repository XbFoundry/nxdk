# Xbox MCP developer server

Install the `cxxmcp` and `lwip` Xbox packages, activate XBDK, and run
`make -C samples/mcp`. The sample uses C++17 and requires C++ exceptions.
Launch the resulting `bin/default.xbe` from a homebrew-capable Xbox dashboard
or boot its XISO.

## Connect

1. Generate a token on your development computer. Keep a local copy for your
   MCP client.

   ```sh
   python -c "import secrets; print(secrets.token_urlsafe(32))" > token.txt
   ```

2. Using your dashboard's file transfer feature, copy the file to
   `E:\xbdk-mcp\token.txt`. The app requires 32 to 128 base64url characters and
   accepts a trailing newline. It refuses to listen until a token is configured.
3. Start the sample and use the URL it displays, such as
   `http://192.168.1.20:8765/mcp`. Configure your MCP client for Streamable HTTP
   and set its `Authorization` header to `Bearer <token>`.

The server uses the Xbox network settings when available and falls back to
DHCP when the settings cannot be read.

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
| `list_files` | Lists up to 32 entries under a named root. Omit `path` to list the root, then use `next_offset` for additional pages. |
| `read_file` | Returns an 8 KiB binary chunk as base64. Start at offset zero and use `next_offset` until `eof`. |
| `tail_log` | Returns the last 8 KiB of a log under the `logs` root as text. |
| `upload_file` | Uploads binary chunks to a pending deployment. Supply the final file `size` and the current `offset` with each chunk. |
| `finish_install` | Marks a deployment ready after its XBE and assets have been uploaded. |
| `launch_app` | Requests launch of a ready deployment's `default.xbe`. The MCP endpoint goes offline when the title starts. |

The read roots are `apps` (`E:\xbdk-mcp\apps`), `logs` (`E:\xbdk-mcp\logs`),
`saves` (`E:\UDATA`), and `title_data` (`E:\TDATA`). Paths within roots use
forward slashes. Each component can contain up to 42 ASCII letters, digits,
spaces, dots, underscores, dashes, and parentheses. The server skips other
names when listing files. It writes only to pending deployments under
`E:\xbdk-mcp\apps`. Games can write their own logs under `E:\xbdk-mcp\logs`
for inspection after returning to the developer server.

The console runs one XBE at a time. Relaunch the developer server from your
dashboard after testing a game. To inspect game state while the game runs,
embed [cxxmcp](../../pkgbuilds/cxxmcp/) and expose your own tools. This sample
uses cxxmcp for JSON-RPC and tool dispatch, with a Streamable HTTP listener
over lwIP.

## Deploy a build or download a save

The included Python 3 client handles the MCP handshake and binary chunking
without additional dependencies.

```sh
python samples/mcp/client.py 192.168.1.20 --token-file token.txt deploy test-build ./my-game/bin --launch
python samples/mcp/client.py 192.168.1.20 --token-file token.txt download saves TITLE/SAVE/data.bin data.bin
```

Deploy a folder containing `default.xbe` and its assets. Retry an interrupted
upload with the same name and unchanged local folder. The server verifies
chunks it already received and appends the rest. Give each new build a new
deployment name. Use the dashboard to remove finished or abandoned deployments.
The client finalizes an install only after every file has transferred.
