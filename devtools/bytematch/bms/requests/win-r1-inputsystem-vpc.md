# inputsystem.vpc: Windows source list (bms-win-r1 to bms-ui-r2)

Retail Windows `bin/inputsystem.dll` (26713286) imports only USER32, KERNEL32, tier0 and
steam_api (4 functions). It imports nothing from SDL2.dll or XInput, and contains no Novint
strings (`NovintGetIHaptics`, `hdl.dll`, ...). So Crowbar's Windows build compiled neither
`joystick_sdl.cpp` (`[!$POSIX]`) nor `novint.cpp` (`[$WIN32]`). `novint.cpp` doesn't compile
against our `CInputSystem` anyway (no `GetHapticsInterfaceAddress` / `AttachWindowToNovintDevices`
members), and `joystick_sdl.cpp` hits SDL's generic `SDL_config.h` `#error` under MSVC.

Suggested change (Windows only; Linux object list is unchanged):

    $File	"joystick_sdl.cpp"		[!$POSIX&&!$WIN32]
    (drop)	$File	"novint.cpp"			[$WIN32]

and `$ImpLib SDL2` only for POSIX if the Windows link should match retail's import table.
Until then bms-win-r1's `build.py` skips both files (`SKIP_SOURCES`).
