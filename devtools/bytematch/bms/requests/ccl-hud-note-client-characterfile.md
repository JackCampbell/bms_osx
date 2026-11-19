# client.so compiles public/CharacterFile.cpp (note for bms-client-r2; file owner bms-cb-world-r2)

Retail client.so has Crowbar's `CCharacter` / `CCharacterFile` code at 0x371970-0x371f20 (`CCharacter::GetName`
0x371970, `GetType` 0x3719b0, `GetSkin` 0x371a00, `GetRawKeyValues` 0x371ae0, `SetType` 0x371bd0, `SetSkin`
0x371c10, `CCharacterFile::LoadCharacterFile` 0x371f20). The client manifest folds that range into link 166
(`public/bone_setup.cpp`); it is `public/CharacterFile.cpp` (bms-cb-world d078f4d0, in bms-cb-ai-r3), linked right
after bone_setup.o.

Since bms-ccl-hud 5385d7ed+, TU 275 (`ProxyUIEngineClient::Get/SetCurrentMultiplayerModel`, both exact) calls
`CCharacterFile::LoadCharacterFile` and the `CCharacter` accessors, so `client_bms.vpc` needs
`$File "$SRCDIR\public\CharacterFile.cpp"` after bone_setup.cpp for client.so to link.
