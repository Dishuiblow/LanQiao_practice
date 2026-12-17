from pathlib import Path
import xml.etree.ElementTree as ET
import os,subprocess,yaml,sys
mdk=Path("16_test/MDK-ARM")
os.chdir(mdk)
xml=ET.parse("16_test.uvprojx")
eide=yaml.safe_load(Path('.eide/eide.yml').read_text(encoding="utf8"))
def flatten(folder):
 return [Path(f["path"]) for f in folder["files"]]+[p for group in folder['folders'] for p in flatten(group)]
paths=[Path(f.text) for f in xml.findall('.//Groups/Group/Files/File/FilePath')]
other=flatten(eide['virtualFolder'])
assert set(paths)==set(other) and len(set(paths))==len(paths)==len(other), (set(paths)-set(other),set(other)-set(paths))
assert all(f.is_file() for f in paths),[f for f in paths if not f.is_file()]
assert not list(Path('.').glob('page.[ch]'))
assert set(Path('../app').glob('*.[ch]')).issubset(paths)
assert set(Path('../Core/Src').glob('*.c')).issubset(paths)
for module in ['tim','uart','adc','dma','rtc']:
 for suffix in ['', '_ex']:
  assert Path('../Drivers/STM32G4xx_HAL_Driver/Src/stm32g4xx_hal_'+module+suffix+'.c') in paths
print('Project lists agree:',len(paths),'entries',len([p for p in paths if p.suffix=='.c']),'C files')
inc=xml.findtext('.//Cads/VariousControls/IncludePath').split(';')
defs=xml.findtext('.//Cads/VariousControls/Define').split(',')
print(inc,defs)
assert all(Path(i) in [Path(j) for j in eide['targets']['16_test']['cppPreprocessAttrs']['incList']] for i in inc)
def run(args):
 p=subprocess.run([str(i) for i in args],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
 if p.stdout:print(p.stdout.decode('gbk',errors='replace')[:1400])
 if p.returncode:sys.exit(p.returncode)
tool=Path('D:/Keil_v5/ARM/ARMCC/Bin')
build=Path('build/verify')
build.mkdir(parents=True,exist_ok=True)
cpu='--cpu=Cortex-M4.fp.sp'
objs=[]
for f in paths:
 if f.suffix not in ('.c','.s'):continue
 obj=build/(f.stem+'.o')
 objs.append(obj)
 if f.suffix=='.s':
  run([tool/'armasm.exe',cpu,'-g',f,'-o',obj])
 else:
  run([tool/'armcc.exe',cpu,'--c99','-O0','--split_sections','-g','-c','--diag_suppress=1,1295']+['-I'+i for i in inc]+['-D'+d for d in defs]+[f,'-o',obj])
run([tool/'armlink.exe',cpu,*objs,'--strict','--scatter','16_test/16_test.sct','--summary_stderr','--info','summarysizes','--callgraph','--map','--list',build/'16_test.map','-o',build/'16_test.axf'])
run([tool/'fromelf.exe','--i32combined',build/'16_test.axf','--output',build/'16_test.hex'])
print("LINKED",len(objs),"objects, HEX", (build/'16_test.hex').stat().st_size)
