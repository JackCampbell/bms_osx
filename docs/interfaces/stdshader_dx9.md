# stdshader_dx9

Interfaces provided by `stdshader_dx9.dll` on Windows and `stdshader_dx9.so` on Linux. [Back to the index](README.md).

## IShaderDLLInternal

The Shader interface versions

- **Version name:** `ShaderDLL004`
- **Declared in:** [materialsystem/IShaderSystem.h](../../materialsystem/IShaderSystem.h#L87)
- **Provided by:** `GetShaderDLLInternal()` in [materialsystem/shaderlib/ShaderDLL.cpp](../../materialsystem/shaderlib/ShaderDLL.cpp#L96)
- **Not in the SP SDK**; compared with Valve's 2018 engine instead

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory, bool bIsMaterialSystem )` |  |
| 1 | `void Disconnect( bool bIsMaterialSystem )` |  |
| 2 | `int ShaderCount() const` | Returns the number of shaders defined in this DLL |
| 3 | `IShader *GetShader( int nShader )` | Returns information about each shader defined in this DLL |
| 4 | `int ShaderComboSemanticsCount() const` | **Added for Black Mesa.** Combo layouts registered by the shaders of this DLL |
| 5 | `const ShaderComboSemantics_t *GetComboSemantics( int n )` | **Added for Black Mesa.** |
