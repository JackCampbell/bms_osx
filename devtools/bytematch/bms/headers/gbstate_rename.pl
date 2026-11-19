#!/usr/bin/perl -pi
# Renames placeholder members of GPU_GBufferState_t, GPU_GodRayState_t (CHANGES 68),
# CascadedShadowMappingState_t (CHANGES 63) and LightState_t (CHANGES 69) in shader, shader API
# and client sources, in place:
#   perl gbstate_rename.pl <files>
# G-buffer state: variables named state, m_GBufferState or g_NewRenderer.m_GBufferState.
# God-ray state: variables named state or m_GodRayState. CSM state: cascadeState.

my $gb = qr/(?:\bstate|\bm_GBufferState)/;

# typed views of the old int arrays
s/\*\s*\(\s*VMatrix\s*\*\s*\)\s*($gb)\.m_nData1\b/$1.m_matWorldToProjection/g;
s/\*\s*\(\s*VMatrix\s*\*\s*\)\s*($gb)\.m_nData4\b/$1.m_matProjectionToWorld/g;
s/\*\s*\(\s*Vector\s*\*\s*\)\s*($gb)\.m_nData3\b/$1.m_vecCameraOrigin/g;
s/\(\s*float\s*\*\s*\)\s*($gb)\.m_nData1\b/$1.m_matWorldToProjection.Base()/g;
s/\(\s*float\s*\*\s*\)\s*($gb)\.m_nData3\b/$1.m_vecCameraOrigin.Base()/g;
s/\(\s*float\s*\*\s*\)\s*($gb)\.m_nLight2\b/$1.m_vecLightOrigin.Base()/g;
s/\bmemcpy\(\s*($gb)\.m_nLight0\s*,/memcpy( &$1.m_vecLightCenter,/g;

# plain renames
s/($gb)\.m_nData6\b/$1.m_nShadowFilterQuality/g;
s/($gb)\.m_flData6\b/$1.m_flInvShadowAtlasSize/g;
s/($gb)\.m_bData0\b/$1.m_bEnabled/g;
s/($gb)\.m_vecData2\b/$1.m_vecLightShadowRect/g;
s/($gb)\.m_flData2\b/$1.m_flInvViewWidth/g;
s/($gb)\.m_flData3\b/$1.m_flInvViewHeight/g;

# god ray (retail stdshader_dx9 combo strings)
s/(\bstate|\bm_GodRayState)\.m_nSampleCount\b/$1._nBlurSampleCombo/g;
s/(\bstate|\bm_GodRayState)\.m_bWorldSpace\b/$1.bWorldSpace/g;

# CSM state, CS:GO names (CHANGES 63)
s/\(\s*const\s+float\s*\*\s*\)\s*&\s*cascadeState\.m_nData1\[\s*0\s*\]/cascadeState.m_vLightDir.Base()/g;
s/&\s*cascadeState\.m_flData2\b/cascadeState.m_vLightColor.Base()/g;
s/\bcascadeState\.m_flData2\b/cascadeState.m_vLightColor.x/g;
s/\bcascadeState\.m_flData3\b/cascadeState.m_vLightColor.y/g;
s/\bcascadeState\.m_flData4\b/cascadeState.m_vLightColor.z/g;
s/\bcascadeState\.m_flData5\b/cascadeState.m_vLightColor.w/g;

# LightState_t's fifth field (CHANGES 69); CMatRenderContext's own bitfield of that name stays
s/\b(lightState|state)(\.|->)m_bCascadedShadowMapping\b/$1$2m_bStaticLight/g;
