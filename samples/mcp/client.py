# SPDX-License-Identifier: MIT

"""Deploy an XBE directory or retrieve a file from the Xbox MCP server."""

import argparse
import base64
import http.client
import ipaddress
import json
import os
from pathlib import Path
import re
import sys


PROTOCOL = "2026-07-28"
DEFAULT_PORT = 8765
NAME = re.compile(r"[a-zA-Z0-9_. ()-]{1,42}\Z")


def configured_endpoint():
    endpoint = os.environ.get("XBDK_MCP_ENDPOINT")
    if not endpoint:
        raise ValueError("Set XBDK_MCP_ENDPOINT to the Xbox IPv4 address and optional port")
    host, separator, port = endpoint.partition(":")
    port = int(port) if separator else DEFAULT_PORT
    if not 1 <= port <= 65535:
        raise ValueError("The Xbox MCP port must be between 1 and 65535")
    return str(ipaddress.IPv4Address(host)), port


def local_path(path):
    workspace = os.path.realpath(os.getcwd())
    resolved = os.path.realpath(path)
    parent = os.path.normcase(workspace)
    target = os.path.normcase(resolved)
    if target != parent and not target.startswith(parent.rstrip(os.sep) + os.sep):
        raise ValueError(f"Local path is outside the working directory: {path}")
    return Path(resolved)


class McpClient:
    def __init__(self, host, port, token):
        self.host = str(ipaddress.IPv4Address(host))
        self.port = port
        self.headers = {
            "Authorization": f"Bearer {token}",
            "Accept": "application/json, text/event-stream",
            "Content-Type": "application/json",
            "MCP-Protocol-Version": PROTOCOL,
        }
        self.request_id = 0
        result = self.request("server/discover")
        if PROTOCOL not in result["supportedVersions"]:
            raise ValueError(f"The Xbox does not support MCP protocol {PROTOCOL}")

    def request(self, method, params=None):
        headers = {**self.headers, "Mcp-Method": method}
        params = dict(params or {})
        params["_meta"] = {
            "io.modelcontextprotocol/protocolVersion": PROTOCOL,
            "io.modelcontextprotocol/clientInfo": {"name": "xbdk-deploy", "version": "0.1.0"},
            "io.modelcontextprotocol/clientCapabilities": {},
        }
        if method == "tools/call":
            headers["Mcp-Name"] = params["name"]
        self.request_id += 1
        message = {"jsonrpc": "2.0", "method": method, "id": self.request_id, "params": params}
        connection = http.client.HTTPConnection(self.host, self.port, timeout=10)
        try:
            connection.request("POST", "/mcp", json.dumps(message).encode(), headers)
            response = connection.getresponse()
            payload = response.read(65537)
            if len(payload) > 65536:
                raise ValueError("Xbox response exceeds the expected size")
            if response.headers.get_content_type() != "application/json":
                raise ValueError(f"Xbox returned HTTP {response.status} {response.reason}")
            envelope = json.loads(payload)
        finally:
            connection.close()
        if envelope["id"] != self.request_id:
            raise ValueError("Xbox returned a mismatched request ID")
        if "error" in envelope:
            raise ValueError(envelope["error"]["message"])
        return envelope["result"]

    def call(self, name, **arguments):
        result = self.request("tools/call", {"name": name, "arguments": arguments})
        if result.get("isError"):
            raise ValueError(result["content"][0]["text"])
        return result["structuredContent"]


def check_name(name):
    if not NAME.fullmatch(name) or name.startswith(" ") or name.endswith((".", " ")):
        raise ValueError(f"Unsupported FATX name {name!r}")


def deployment_files(directory, app):
    check_name(app)
    if not directory.is_dir():
        raise ValueError("Select a directory containing default.xbe")
    files = []
    seen = set()
    for path in sorted(directory.rglob("*")):
        if path.is_symlink():
            raise ValueError(f"Symbolic links are unsupported: {path}")
        relative = path.relative_to(directory)
        for part in relative.parts:
            check_name(part)
        remote = relative.as_posix()
        if len(f"E:/xbdk-mcp/apps/{app}/{remote}") >= 260:
            raise ValueError(f"Xbox path is too long: {remote}")
        if remote.lower() in seen:
            raise ValueError(f"Paths collide on FATX: {remote}")
        seen.add(remote.lower())
        if path.is_dir():
            continue
        if not path.is_file() or path.stat().st_size > 0xffffffff:
            raise ValueError(f"Unsupported Xbox file: {path}")
        files.append((path, remote))
    xbe = next((path for path, remote in files if remote.lower() == "default.xbe"), None)
    if xbe is None:
        raise ValueError("The deployment must contain default.xbe")
    with xbe.open("rb") as source:
        if xbe.stat().st_size < 0x178 or source.read(4) != b"XBEH":
            raise ValueError("default.xbe does not have an XBE header")
    return files


def deploy(client, directory, app, launch, partition="E"):
    if directory.is_symlink():
        raise ValueError("Select a directory containing default.xbe")
    directory = local_path(directory)
    files = deployment_files(directory, app)
    chunk_size = client.call("console_info")["file_chunk_bytes"]
    for path, remote in files:
        print(f"Uploading {remote}", file=sys.stderr)
        offset = 0
        with path.open("rb") as source:
            size = path.stat().st_size
            while True:
                chunk = source.read(chunk_size)
                result = client.call(
                    "upload_file", app=app, partition=partition, path=remote, offset=offset, size=size,
                    data=base64.b64encode(chunk).decode("ascii"),
                )
                offset += len(chunk)
                if result["next_offset"] != offset:
                    raise ValueError(f"Upload offset mismatch for {remote}")
                if offset == size:
                    break
                if not chunk or offset > size:
                    raise ValueError(f"Source file changed during upload: {path}")
    client.call("finish_install", app=app, partition=partition)
    if launch:
        client.call("launch_app", app=app, partition=partition)
    print(f"Deployment {app} on {partition}: is ready.")


def download(client, root, path, destination, partition=None):
    destination = local_path(destination)
    offset = 0
    expected_size = None
    args = {"root": root, "path": path}
    if partition is not None:
        args["partition"] = partition
    with destination.open("xb") as target:
        try:
            while True:
                result = client.call("read_file", offset=offset, **args)
                chunk = base64.b64decode(result["data"], validate=True)
                offset += len(chunk)
                size = result["size"]
                if expected_size is None:
                    expected_size = size
                if (size != expected_size or result["next_offset"] != offset or offset > size
                        or result["eof"] != (offset == size) or (not chunk and not result["eof"])):
                    raise ValueError("The Xbox file changed or returned an invalid offset")
                target.write(chunk)
                if result["eof"]:
                    break
        except BaseException:
            target.close()
            destination.unlink()
            raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--token-file", type=Path, required=True)
    commands = parser.add_subparsers(dest="command", required=True)
    upload = commands.add_parser("deploy", help="Upload a build and mark it ready")
    upload.add_argument("app", help="A new deployment folder name")
    upload.add_argument("directory", type=Path, help="Local directory containing default.xbe")
    upload.add_argument("--launch", action="store_true")
    upload.add_argument("--partition", choices=("E", "F", "G"), default="E")
    get = commands.add_parser("download", help="Download a binary file to a new local path")
    get.add_argument("root", choices=("apps", "logs", "saves", "title_data"))
    get.add_argument("path")
    get.add_argument("destination", type=Path)
    get.add_argument("--partition", choices=("E", "F", "G"), help="Partition of the apps root")
    args = parser.parse_args()
    try:
        host, port = configured_endpoint()
        token = local_path(args.token_file).read_text(encoding="ascii").rstrip("\r\n")
        if not re.fullmatch(r"[a-zA-Z0-9_-]{32,128}", token):
            raise ValueError("The token must contain 32 to 128 base64url characters")
        client = McpClient(host, port, token)
        if args.command == "deploy":
            deploy(client, args.directory, args.app, args.launch, args.partition)
        else:
            download(client, args.root, args.path, args.destination, args.partition)
    except (OSError, ValueError, KeyError, http.client.HTTPException) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
