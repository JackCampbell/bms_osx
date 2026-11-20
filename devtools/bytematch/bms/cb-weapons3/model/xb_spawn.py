# xen_barrel Spawn: m_fRange set before m_fIntensity (retail notifies 0x404 first), and the model switch's
# case order (retail lays out adolescent in line, then cold blocks exploder, semilarge, small, infant, large).
D = '\t\t\tdefault:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus.mdl";\n\t\t\t\tbreak;\n'
S = '\t\t\tcase XEN_BARREL_CACTUS_SEMILARGE:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus_semilarge.mdl";\n\t\t\t\tbreak;\n'
A = '\t\t\tcase XEN_BARREL_CACTUS_ADOLESCENT:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus_adolescent.mdl";\n\t\t\t\tbreak;\n'
I = '\t\t\tcase XEN_BARREL_CACTUS_INFANT:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus_infant.mdl";\n\t\t\t\tbreak;\n'
E = '\t\t\tcase XEN_BARREL_CACTUS_EXPLODER:\n\t\t\tcase XEN_BARREL_CACTUS_REGENERATOR:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus_exploder.mdl";\n\t\t\t\tbreak;\n'
L = '\t\t\tcase XEN_BARREL_INTERLOPER:\n\t\t\t\tszModel = "models/props_xen/interloper/int_cyst_large.mdl";\n\t\t\t\tbreak;\n'
M = '\t\t\tcase XEN_BARREL_INTERLOPER_SMALL:\n\t\t\t\tszModel = "models/props_xen/interloper/int_cyst_small.mdl";\n\t\t\t\tbreak;\n'
C = '\t\t\tcase XEN_BARREL_CACTUS:\n\t\t\t\tszModel = "models/props_xen/foliage/xen_barrel_cactus.mdl";\n\t\t\t\tbreak;\n'
CUR = D + S + A + I + E + L + M
R1 = ('\t\t\t\tm_pLight->m_fIntensity = sk_xen_barrel_light_intensity.GetFloat();\n\t\t\t\tm_pLight->m_fRange = m_fLightRadius;\n',
      '\t\t\t\tm_pLight->m_fRange = m_fLightRadius;\n\t\t\t\tm_pLight->m_fIntensity = sk_xen_barrel_light_intensity.GetFloat();\n')
R2 = ('\t\t\t\tm_pLight->m_fIntensity = sk_xen_barrel_light_intensity_interloper.GetFloat();\n\t\t\t\tm_pLight->m_fRange = m_fLightRadius;\n',
      '\t\t\t\tm_pLight->m_fRange = m_fLightRadius;\n\t\t\t\tm_pLight->m_fIntensity = sk_xen_barrel_light_intensity_interloper.GetFloat();\n')
ORDERS = {
    'rule': D + A + L + I + M + S + E,
    'rule_dlast': A + L + I + M + S + E + D,
    'rule_c': C + A + L + I + M + S + E + D,
    'rev': D + E + S + M + I + L + A,
    'enum': C + S + A + I + E + L + M + D,
}
VARIANTS = {'r12': [R1, R2]}
for k, v in ORDERS.items():
    VARIANTS['c_' + k] = [(CUR, v)]
    VARIANTS['r12_c_' + k] = [R1, R2, (CUR, v)]
