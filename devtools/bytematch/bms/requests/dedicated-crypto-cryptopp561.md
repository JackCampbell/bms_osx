# Request from bms-dedicated: common/crypto.cpp against Crypto++ 5.6.1 (owner: bms-headers)

Patch: `dedicated-crypto-cryptopp561.patch` switches the 17 Crypto++ includes of
`common/crypto.cpp` from the leak's `external/crypto++-5.6.3/` to `external/crypto++-5.61/`.

Result: every function of crypto.o (61 CCrypto/encoder functions plus 917 Crypto++ header
templates instantiated in it) is byte-exact in dedicated_srv.so: 978/978, 100% of bytes, against
940/974 (83.4% of bytes) with 5.6.3. This settles the version question left open in
thirdparty-static.md: Black Mesa uses Crypto++ 5.6.1, so the prebuilt `libcryptopp.a` linked into
dedicated and filesystem_stdio (GCC 4.8.1 steamrt2) should be rebuilt from `external/crypto++-5.61`
if anyone takes it on. filesystem_stdio.so and vpk get the same crypto.cpp.
