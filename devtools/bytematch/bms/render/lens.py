import re,subprocess,sys
# usage: lens.py <module.so> <retail_addr_hex> <size> <obj.o> <symbol>  -> first instruction-length/opcode differences
OD='/opt/homebrew/opt/llvm/bin/llvm-objdump'
def ld(args):
    out=[]
    for l in subprocess.run([OD,'-d','-M','intel']+args,capture_output=True,text=True).stdout.split('\n'):
        m=re.match(r'\s+([0-9a-f]+):\s+((?:[0-9a-f]{2} )+)\s*(\S+)\s*(.*)',l)
        if m: out.append((int(m.group(1),16),len(m.group(2).split()),m.group(3),m.group(4)[:50]))
    return out
so,a,n,o,s=sys.argv[1:6]; a=int(a,16); n=int(n)
r=ld(['--start-address=%d'%a,'--stop-address=%d'%(a+n),so]); q=ld(['--disassemble-symbols='+s,o])
k=0
for x,y in zip(r,q):
    if x[1]!=y[1] or x[2]!=y[2]:
        print(hex(x[0]-r[0][0]),x[1:],'|',hex(y[0]-q[0][0]),y[1:]); k+=1
        if k>6: break
