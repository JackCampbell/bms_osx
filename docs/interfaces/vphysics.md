# vphysics

Interfaces provided by `vphysics.dll` on Windows and `vphysics.so` on Linux. [Back to the index](README.md).

## IPhysics

- **Version name:** `VPhysics031`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L135)
- **Provided by:** `CPhysicsInterface` in [vphysics/main.cpp](../../vphysics/main.cpp#L127)

| # | Function | Notes |
|--:|---|---|
| 0 | `bool Connect( CreateInterfaceFn factory )` | From `IAppSystem`. |
| 1 | `void Disconnect()` | From `IAppSystem`. |
| 2 | `void *QueryInterface( const char *pInterfaceName )` | From `IAppSystem`. Here's where systems can access other interfaces implemented by this object Returns NULL if it doesn't implement the requested interface |
| 3 | `InitReturnVal_t Init()` | From `IAppSystem`. Init, shutdown |
| 4 | `void Shutdown()` | From `IAppSystem`. |
| 5 | `const AppSystemInfo_t* GetDependencies()` | **Added for Black Mesa.** From `IAppSystem`. Returns all dependent libraries |
| 6 | `AppSystemTier_t GetTier()` | **Added for Black Mesa.** From `IAppSystem`. Returns the tier |
| 7 | `void Reconnect( CreateInterfaceFn factory, const char *pInterfaceName )` | **Added for Black Mesa.** From `IAppSystem`. Reconnect to a particular interface |
| 8 | `IPhysicsEnvironment *CreateEnvironment( void )` |  |
| 9 | `void DestroyEnvironment( IPhysicsEnvironment * )` |  |
| 10 | `IPhysicsEnvironment *GetActiveEnvironmentByIndex( int index )` |  |
| 11 | `IPhysicsObjectPairHash *CreateObjectPairHash()` | Creates a fast hash of pairs of objects Useful for maintaining a table of object relationships like pairs that do not collide. |
| 12 | `void DestroyObjectPairHash( IPhysicsObjectPairHash *pHash )` |  |
| 13 | `IPhysicsCollisionSet *FindOrCreateCollisionSet( unsigned int id, int maxElementCount )` | holds a cache of these by id. So you can get by id to search for the previously created set UNDONE: Sets are currently limited to 32 elements. More elements will return NULL in create. NOTE: id is not allowed to be zero. |
| 14 | `IPhysicsCollisionSet *FindCollisionSet( unsigned int id )` |  |
| 15 | `void DestroyAllCollisionSets()` |  |

## IPhysicsCollision

- **Version name:** `VPhysicsCollision007`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L179)
- **Provided by:** `CPhysicsCollision` in [vphysics/physics_collide.cpp](../../vphysics/physics_collide.cpp#L150)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsCollision( void )` |  |
| 2 | 1 | `CPhysConvex *ConvexFromVerts( Vector **pVerts, int vertCount )` | produce a convex element from verts (convex hull around verts) |
| 3 | 2 | `CPhysConvex *ConvexFromPlanes( float *pPlanes, int planeCount, float mergeDistance )` | produce a convex element from planes (csg of planes) |
| 4 | 3 | `float ConvexVolume( CPhysConvex *pConvex )` | calculate volume of a convex element |
| 5 | 4 | `float ConvexSurfaceArea( CPhysConvex *pConvex )` |  |
| 6 | 5 | `void SetConvexGameData( CPhysConvex *pConvex, unsigned int gameData )` | store game-specific data in a convex solid |
| 7 | 6 | `void ConvexFree( CPhysConvex *pConvex )` | If not converted, free the convex elements with this call |
| 8 | 7 | `CPhysConvex *BBoxToConvex( const Vector &mins, const Vector &maxs )` |  |
| 9 | 8 | `CPhysConvex *ConvexFromConvexPolyhedron( const CPolyhedron &ConvexPolyhedron )` | produce a convex element from a convex polyhedron |
| 10 | 9 | `void ConvexesFromConvexPolygon( const Vector &vPolyNormal, const Vector *pPoints, int iPointCount, CPhysConvex **pOutput )` | produce a set of convex triangles from a convex polygon, normal is assumed to be on the side with forward point ordering, which should be clockwise, output will need to be able to hold exactly (iPointCount-2) convexes |
| 11 | 10 | `CPhysPolysoup *PolysoupCreate( void )` | concave objects create a triangle soup |
| 12 | 11 | `void PolysoupDestroy( CPhysPolysoup *pSoup )` | destroy the container and memory |
| 13 | 12 | `void PolysoupAddTriangle( CPhysPolysoup *pSoup, const Vector &a, const Vector &b, const Vector &c, int materialIndex7bits )` | add a triangle to the soup |
| 14 | 13 | `CPhysCollide *ConvertPolysoupToCollide( CPhysPolysoup *pSoup, bool useMOPP )` | convert the convex into a compiled collision model |
| 15 | 14 | `CPhysCollide *ConvertConvexToCollide( CPhysConvex **pConvex, int convexCount )` | Convert an array of convex elements to a compiled collision model (this deletes the convex elements) |
| 16 | 15 | `CPhysCollide *ConvertConvexToCollideParams( CPhysConvex **pConvex, int convexCount, const convertconvexparams_t &convertParams )` |  |
| 17 | 16 | `void DestroyCollide( CPhysCollide *pCollide )` | Free a collide that was created with ConvertConvexToCollide() |
| 18 | 17 | `int CollideSize( CPhysCollide *pCollide )` | Get the memory size in bytes of the collision model for serialization |
| 19 | 18 | `int CollideWrite( char *pDest, CPhysCollide *pCollide, bool bSwap = false )` | serialize the collide to a block of memory |
| 20 | 19 | `CPhysCollide *UnserializeCollide( char *pBuffer, int size, int index )` | unserialize the collide from a block of memory |
| 21 | 20 | `float CollideVolume( CPhysCollide *pCollide )` | compute the volume of a collide |
| 22 | 21 | `float CollideSurfaceArea( CPhysCollide *pCollide )` | compute surface area for tools |
| 23 | 22 | `Vector CollideGetExtent( const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, const Vector &direction )` | Get the support map for a collide in the given direction |
| 24 | 23 | `void CollideGetAABB( Vector *pMins, Vector *pMaxs, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles )` | Get an AABB for an oriented collision model |
| 25 | 24 | `void CollideGetMassCenter( CPhysCollide *pCollide, Vector *pOutMassCenter )` |  |
| 26 | 25 | `void CollideSetMassCenter( CPhysCollide *pCollide, const Vector &massCenter )` |  |
| 27 | 26 | `Vector CollideGetOrthographicAreas( const CPhysCollide *pCollide )` | get the approximate cross-sectional area projected orthographically on the bbox of the collide NOTE: These are fractional areas - unitless. Basically this is the fraction of the OBB on each axis that would be visible if the object were rendered orthographically. NOTE: This has been precomputed when the collide was built or this function will return 1,1,1 |
| 28 | 27 | `void CollideSetOrthographicAreas( CPhysCollide *pCollide, const Vector &areas )` |  |
| 29 | 28 | `int CollideIndex( const CPhysCollide *pCollide )` | query the vcollide index in the physics model for the instance |
| 30 | 29 | `CPhysCollide *BBoxToCollide( const Vector &mins, const Vector &maxs )` | Convert a bbox to a collide |
| 31 | 30 | `int GetConvexesUsedInCollideable( const CPhysCollide *pCollideable, CPhysConvex **pOutputArray, int iOutputArrayLimit )` |  |
| 32 | 33 | `void TraceBox( const Vector &start, const Vector &end, const Vector &mins, const Vector &maxs, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, trace_t *ptr )` | Trace an AABB against a collide |
| 33 | 32 | `void TraceBox( const Ray_t &ray, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, trace_t *ptr )` |  |
| 34 | 31 | `void TraceBox( const Ray_t &ray, unsigned int contentsMask, IConvexInfo *pConvexInfo, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, trace_t *ptr )` |  |
| 35 | 34 | `void TraceCollide( const Vector &start, const Vector &end, const CPhysCollide *pSweepCollide, const QAngle &sweepAngles, const CPhysCollide *pCollide, const Vector &collideOrigin, const QAngle &collideAngles, trace_t *ptr )` | Trace one collide against another |
| 36 | 35 | `bool IsBoxIntersectingCone( const Vector &boxAbsMins, const Vector &boxAbsMaxs, const truncatedcone_t &cone )` | relatively slow test for box vs. truncated cone |
| 37 | 36 | `void VCollideLoad( vcollide_t *pOutput, int solidCount, const char *pBuffer, int size, bool swap = false )` | loads a set of solids into a vcollide_t |
| 38 | 37 | `void VCollideUnload( vcollide_t *pVCollide )` | destroyts the set of solids created by VCollideLoad |
| 39 | 38 | `IVPhysicsKeyParser *VPhysicsKeyParserCreate( const char *pKeyData )` | begins parsing a vcollide. NOTE: This keeps pointers to the text If you free the text and call members of IVPhysicsKeyParser, it will crash |
| 40 | 39 | `void VPhysicsKeyParserDestroy( IVPhysicsKeyParser *pParser )` | Free the parser created by VPhysicsKeyParserCreate |
| 41 | 40 | `int CreateDebugMesh( CPhysCollide const *pCollisionModel, Vector **outVerts )` | creates a list of verts from a collision mesh |
| 42 | 41 | `void DestroyDebugMesh( int vertCount, Vector *outVerts )` | destroy the list of verts created by CreateDebugMesh |
| 43 | 42 | `ICollisionQuery *CreateQueryModel( CPhysCollide *pCollide )` | create a queryable version of the collision model |
| 44 | 43 | `void DestroyQueryModel( ICollisionQuery *pQuery )` | destroy the queryable version |
| 45 | 44 | `IPhysicsCollision *ThreadContextCreate( void )` |  |
| 46 | 45 | `void ThreadContextDestroy( IPhysicsCollision *pThreadContex )` |  |
| 47 | 46 | `CPhysCollide *CreateVirtualMesh( const virtualmeshparams_t &params )` |  |
| 48 | 47 | `bool SupportsVirtualMesh()` |  |
| 49 | 48 | `bool GetBBoxCacheSize( int *pCachedSize, int *pCachedCount )` |  |
| 50 | 49 | `CPolyhedron *PolyhedronFromConvex( CPhysConvex * const pConvex, bool bUseTempPolyhedron )` | extracts a polyhedron that defines a CPhysConvex's shape |
| 51 | 50 | `void OutputDebugInfo( const CPhysCollide *pCollide )` | dumps info about the collide to Msg() |
| 52 | 51 | `unsigned int ReadStat( int statID )` |  |

## IPhysicsSurfaceProps

- **Version name:** `VPhysicsSurfaceProps001`
- **Declared in:** [public/vphysics_interface.h](../../public/vphysics_interface.h#L971)
- **Provided by:** `CPhysicsSurfaceProps` in [vphysics/physics_material.cpp](../../vphysics/physics_material.cpp#L172)

| Linux | Windows | Function | Notes |
|--:|--:|---|---|
| 0 | 0 | `~IPhysicsSurfaceProps( void )` |  |
| 2 | 1 | `int ParseSurfaceData( const char *pFilename, const char *pTextfile )` | parses a text file containing surface prop keys |
| 3 | 2 | `int SurfacePropCount( void ) const` | current number of entries in the database |
| 4 | 3 | `int GetSurfaceIndex( const char *pSurfacePropName ) const` |  |
| 5 | 4 | `void GetPhysicsProperties( int surfaceDataIndex, float *density, float *thickness, float *friction, float *elasticity ) const` |  |
| 6 | 5 | `surfacedata_t *GetSurfaceData( int surfaceDataIndex )` |  |
| 7 | 6 | `const char *GetString( unsigned short stringTableIndex ) const` |  |
| 8 | 7 | `const char *GetPropName( int surfaceDataIndex ) const` |  |
| 9 | 8 | `void SetWorldMaterialIndexTable( int *pMapArray, int mapSize )` | sets the global index table for world materials UNDONE: Make this per-CPhysCollide |
| 10 | 9 | `void GetPhysicsParameters( int surfaceDataIndex, surfacephysicsparams_t *pParamsOut ) const` | NOTE: Same as GetPhysicsProperties, but maybe more convenient |
