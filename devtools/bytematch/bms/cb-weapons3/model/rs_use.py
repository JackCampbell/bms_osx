C0 = '\t\tif ( pActivator && pActivator->IsPlayer() && gpGlobals->curtime > m_flNextPlayerUseSound )\n\t\t{\n'
A1 = '\t\t\t\tm_flNextPlayerUseSound = gpGlobals->curtime + m_flNextUnlockedUse;\n'
A2 = '\t\t\t\tm_flNextPlayerUseSound = gpGlobals->curtime + m_flNextLockedUse;\n'
TOP = [(C0, '\t\tfloat flCurTime = gpGlobals->curtime;\n' + C0.replace('gpGlobals->curtime', 'flCurTime')),
       (A1, A1.replace('gpGlobals->curtime', 'flCurTime')), (A2, A2.replace('gpGlobals->curtime', 'flCurTime'))]
IN = [(C0, C0 + '\t\t\tfloat flCurTime = gpGlobals->curtime;\n'),
      (A1, A1.replace('gpGlobals->curtime', 'flCurTime')), (A2, A2.replace('gpGlobals->curtime', 'flCurTime'))]
TOPC = [(C0, '\t\tfloat flCurTime = gpGlobals->curtime;\n' + C0.replace('gpGlobals->curtime', 'flCurTime'))]
NEST = [(C0, '\t\tif ( pActivator && pActivator->IsPlayer() )\n\t\tif ( gpGlobals->curtime > m_flNextPlayerUseSound )\n\t\t{\n')]
GET = [(C0, C0.replace('gpGlobals->curtime > m_flNextPlayerUseSound', 'm_flNextPlayerUseSound < gpGlobals->curtime'))]
VARIANTS = {'0': [], 'TOP': TOP, 'IN': IN, 'TOPC': TOPC, 'NEST': NEST, 'GET': GET}
