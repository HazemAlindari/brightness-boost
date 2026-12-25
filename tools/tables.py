import subprocess,re,struct
o=subprocess.run(['ioreg','-p','IODeviceTree','-r','-n','backlight','-l','-w0'],capture_output=True,text=True).stdout
def raw(k): return bytes.fromhex(re.search(r'"%s" = <([0-9a-f]+)>'%k,o).group(1))
def u32(k): return struct.unpack('<i',raw(k))[0]
p1=struct.unpack('<%dH'%(len(raw('milliAmps2DACTablePart1'))//2),raw('milliAmps2DACTablePart1'))
p2=struct.unpack('<%dH'%(len(raw('milliAmps2DACTablePart2'))//2),raw('milliAmps2DACTablePart2'))
idac=struct.unpack('<%dI'%(len(raw('iDAC2MilliAmpsTable'))//4),raw('iDAC2MilliAmpsTable'))
m1=u32('milliAmps2DACPart1MaxCurrent')/65536; m2=u32('milliAmps2DACPart2MaxCurrent')/65536
print('part1: %d entries 0..%.3f mA, part2: %d entries ..%.3f mA, last DAC=%d'%(len(p1),m1,len(p2),m2,p2[-1]))
print('iDAC2mA: %d entries, first=%.5f last=%.5f (x full scale?)'%(len(idac),idac[0]/65536,idac[-1]/65536))
def ma2dac(ma):
    if ma<=m1: x=ma/m1*(len(p1)-1); t=p1
    else: x=(ma-m1)/(m2-m1)*(len(p2)-1); t=p2
    i=min(int(x),len(t)-2); return t[i]+(t[i+1]-t[i])*(x-i)
c0,c1,c2=[u32('nits2mAmps%sOrderCoef'%s)/65536 for s in('0th','1st','2nd')]
Lmax=u32('LmaxProduct')/65536; cmax=u32('calibratedMaxCurrent')/65536; cmid=u32('calibratedMidCurrent')/65536
print('nits2mA coefs',c0,c1,c2,' Lmax',Lmax,' calibratedMax mA %.3f mid %.3f'%(cmax,cmid))
for n in (140,300,500,525,550,600,620,650):
    x=n/Lmax; ma=c0+c1*x+c2*x*x
    print('  %4d nits -> %.2f mA (model) -> DAC %s'%(n,ma,'%.0f'%ma2dac(ma) if ma<=m2 else 'OVER full scale'))
print('calibratedMaxCurrent %.3f mA -> DAC %.0f ; full scale %.2f mA -> DAC %d'%(cmax,ma2dac(cmax),m2,p2[-1]))
