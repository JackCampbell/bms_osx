# Steam multiplayer on Apple Silicon

Tested December 12, 2026 on macOS 26.5.2. The Steam app cache lists `bms.exe` for the client, app 362890, and `srcds.exe -steam -game bms` for the dedicated server, app 346680.

## Checks

* Both arm64 launchers compiled and linked. The client, listen server, browser and dedicated modules used incremental links with existing int47 objects. Waf configured the dedicated graph without campaign resources or Metal. I did not run a complete clean build.
* I used the installed compatibility tool's `waitforexitandrun` command with the dedicated app's executable and arguments. The private server used the current map, game files and configuration from Steam depot 346681 plus the shared Black Mesa assets. Its stdin was closed to simulate Steam launching it without a terminal.
* The server loaded the installed Steam client library, received an anonymous game server ID and initialized Workshop. A server-browser query on 127.0.0.1 port 27668 returned Black Mesa: Deathmatch, map `dm_crossfire`, game directory `bms`, zero players and four slots. I stopped the server with SIGINT after verifying the reply.
* The LAN check used `-insecure` and a loopback bind. I left out `-nomaster` for the final check because it prevented the server from publishing its map and slots to the Steam query interface.
* The launcher tests cover `+connect`, passwords, mod selection, older launchers, mismatched IDs and preserving existing files. Run `python3.11 -B -m unittest discover -s devtools/bytematch/bms/macos/install` from the repository root.

The graphical test stopped during a macOS WindowServer hang. This run did not verify joining a match through the Steam UI, public servers or VAC.
