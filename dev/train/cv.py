import yaml,sys; from mm import *; from ctranslate2.converters import MarianConverter
d,npz,out=sys.argv[1:4]; S,T=spms(d)
for n,p in(('s',S),('t',T)): yaml.safe_dump({p.id_to_piece(i):i for i in range(p.get_piece_size())},open(f'v.{d}.{n}.yml','w'),allow_unicode=True)
MarianConverter(npz,[f'v.{d}.s.yml',f'v.{d}.t.yml']).convert(out,quantization='int8',force=True)
