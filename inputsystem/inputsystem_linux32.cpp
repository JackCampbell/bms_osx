//========= Copyright Crowbar Collective, All rights reserved. ============//
//
// Purpose: Linux32 input system singleton
//
//===========================================================================//

#include "inputsystem.h"

class CInputSystemLinux32 : public CInputSystem
{
public:
	CInputSystemLinux32();
	virtual ~CInputSystemLinux32();
	virtual InitReturnVal_t Init();
	virtual void Shutdown();
};

static CInputSystemLinux32 g_InputSystem;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CInputSystem, IInputSystem,
						INPUTSYSTEM_INTERFACE_VERSION, g_InputSystem );

CInputSystemLinux32::~CInputSystemLinux32()
{
}

CInputSystemLinux32::CInputSystemLinux32()
{
}

InitReturnVal_t CInputSystemLinux32::Init()
{
	return CInputSystem::Init();
}

void CInputSystemLinux32::Shutdown()
{
	CInputSystem::Shutdown();
}
