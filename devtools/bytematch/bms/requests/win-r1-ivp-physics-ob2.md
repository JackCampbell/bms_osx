# ivp_physics.vpc Windows `/Ob2` (bms-win-r1 to bms-tier-r3)

`ivp/ivp_physics/ivp_physics.vpc` line 98 currently sets `$InlineFunctionExpansion "Only __inline (/Ob1)"`
under `$Compiler [$WINDOWS]`.

Retail Windows `vphysics.dll` (26713286) was compiled with `/Ob2` for `ivp_physics` (same as HL2
Anniversary `lane-win32-4`): e.g. `IVP_Impact_Solver::do_impact` inlines `get_relative_speed_vector`
and `IVP_Core::clip_velocity`, `IVP_Mindist_Manager::create_exact_mindists` inlines `IVP_Mindist`
ctor, and `IVP_Car_System_Real_Wheels` ctor inlines `IVP_Car_System` ctor and `do_steering_wheel`
(all non-`inline` same-TU functions). Note `havana_constraints` stays `/Ob1`.

Removing the `$InlineFunctionExpansion "Only __inline (/Ob1)"` override in `ivp_physics.vpc`
(so it inherits `/Ob2` from `source_lib_win32_release.vpc`), together with
`win-r1-ivp-win-layouts.patch`, pushed Windows `vphysics.dll` from **59.9% -> 94.6% found bytes**
(**3,131 / 3,178 functions**, **90.7% of retail non-CRT bytes covered**).
