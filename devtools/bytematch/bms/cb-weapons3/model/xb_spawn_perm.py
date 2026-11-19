# xen_barrel Spawn: every model-switch order with default first and adolescent second (the in-line case),
# all with m_fRange set before m_fIntensity (xb_spawn.py)
import itertools, os
exec(open(os.path.join(os.path.dirname(__file__), 'xb_spawn.py')).read())
G = dict(S=S, I=I, E=E, L=L, M=M)
VARIANTS = {}
for p in itertools.permutations('SIELM'):
    VARIANTS['DA' + ''.join(p)] = [R1, R2, (CUR, D + A + ''.join(G[c] for c in p))]
