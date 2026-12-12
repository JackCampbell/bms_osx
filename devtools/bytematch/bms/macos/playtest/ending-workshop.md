# Mac ending and Workshop checks

Checked December 11, 2026 on Apple Silicon.

## Anomalous Improvements ending

I compared the Mac recordings `59-Aftermath`, `60-Job-offer` and `61-Credits` with
[Stigo's December 7 Anomalous Improvements playthrough](https://www.youtube.com/watch?v=_aeZkeuuE-s&t=371s).
The video identifies the update by name. I excluded older playthroughs.

| Reference time | What I saw in both recordings |
| --- | --- |
| 6:11 to 6:53 | The HUD stays visible as G-Man appears after the fight. |
| 7:09 to 7:46 | The HUD disappears for the dam, portal and start of the tram scene. |
| 8:13 and 9:47 | The HUD returns on the tram and remains visible on the hired screen. |
| 10:19, 11:27, 13:00 and 13:35 | The credits display names against black. |

These checks cover scene order and HUD visibility. The recordings differ in camera angle, health, captions and exposure. I did not use them to judge pixel colors or exact timing.

### Warnings during the fight

* The installed `bm_c5a1a` map has 12 point lights that request medium shadows, six faces each. Both retail clients contain the 48-slot limit in their diagnostics. This explains the four failed six-face requests in the Mac log. I haven't verified which lights retail drops.
* The retail Gargantua material refers to `GargCharge`. I found no matching name in either retail client binary or in the Mac client registration code. I couldn't confirm a visible difference in the glow.

## Workshop

A signed-in Steam launch through NotProton found Blue Shift item `2424633574` and logged a negative size. The Steam manifest lists 16,653,771,888 bytes. The Mac engine now reads the 64-bit installed size and skips results with no valid installation path.

I used a private game copy, a temporary home and a test Steam interface to repeat the launch without changing the player's Steam settings. I rebuilt the affected engine files and ran the installed NotProton compatibility tool with OpenGL, windowed at 960x540, without audio.

1. Put the mod only in `steamapps/workshop/content/362890/2424633574/bshift`. Keep the game root free of any local `bshift` copy.
2. Launch Black Mesa. Open Add-ons, select Games, pick Blue Shift and confirm Switch Game. The menu reported the Workshop ID and restarted the process with the absolute mod path.
3. Launch again with `-game bshift`. Check the Blue Shift menu and load `bs_c0m0a`.

A standalone Workshop game has its own `gameinfo.txt`. The base game should list it under Games without mounting its assets over the main campaign.

The Blue Shift menu rendered. The first map showed the title sequence, then the tram moving past the platform and out into the canyon. Two captures 21 seconds apart showed the player moving with the tram. The process exited with code 0. The log also reported a missing base-game background map and a campaign parse warning. Neither prevented this launch.

For a separate mount check, I supplied two items to the test interface at once. One reported the Blue Shift install size from the signed-in manifest. The other contained a single 87-byte VPK with a unique cfg file. The engine printed `16653771888` and `87`, mounted the VPK at startup and executed the cfg from it.

The test interface supplied the subscription and installation results. This run did not exercise Steam downloads, preview images, Cloud, audio or the rest of Blue Shift.
