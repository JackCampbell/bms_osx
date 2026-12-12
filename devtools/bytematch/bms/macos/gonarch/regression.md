# Mac physics checks, 2026-12-11

Private arm64 int47 clones used Metal, the invisible launcher and offline app 480.
Logs are under `/Volumes/Expansion/mac-ports/blackmesa-work/physics-15c08b3-2307/`.

* In `gonarch/race.log`, the 03:34 autosave reached state 19. Both 5,000-damage hits landed at 764.58. The map broke Gonarch and the exit at 771.70. Both entity searches returned zero.
* In `gonarch/175.log`, stock int47 restored no boss and one exit. The death sequence retried every second.
* In `fix/console.log`, int47 with the rebuilt scripted.cpp object restored the same save. The map animated the floor and broke the exit once at 881.91. Subsequent searches found no exit.
* The resource stop interrupted the stock bms-174 load and the IVP autosave run after its first stress command. Neither the IVP reload loop nor the complete regress.py sequence ran.
