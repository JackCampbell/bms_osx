# Request to bms-headers-r2: `public/pixelwriter.h` G16R16F flags

Retail shaderapidx9 `LockTexture` (0x... `_Z11LockTexture...`, inlines `CPixelWriter::SetPixelMemory`) stores
`m_nFlags = 1` (`PIXELWRITER_USING_FLOAT_FORMAT` only) in the `IMAGE_FORMAT_G16R16F` case (size 4, R shift 16,
masks 0xFFFF/0xFFFF/0/0); ours stores 3 (`FLOAT | 16BIT_FLOAT`). `render-pixelwriter-g16r16f-flags.patch`
fixes that constant. Measured by bms-render-r2 (texturedx8.o, i386 image): the constant difference goes away;
`LockTexture` is still a near miss because three float cases (sizes 8, 16, 2) store their shift members in a
different order than retail, probably the position of the Crowbar-added `G16R16F`/`R16F` cases in the switch
(CS:GO's header has neither). No other render TU changes status.
