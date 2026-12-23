import sys,time,ctranslate2 as ct; from mm import spms
d,i,o,a,b=sys.argv[1:6]; S,T=spms(d); L=open(i,encoding='utf8').read().split('\n')[int(a):int(b)]; t=ct.Translator('ct_'+d,compute_type='int8',inter_threads=1,intra_threads=4); z=time.time()
r=t.translate_batch([S.encode(x,out_type=str) for x in L],beam_size=int(sys.argv[6]) if len(sys.argv)>6 else 2,max_batch_size=1500,batch_type='tokens',max_decoding_length=250)
open(o,'w').write(''.join(T.decode(x.hypotheses[0]).replace('\n',' ')+'\n' for x in r)); print(len(L),'句',round(time.time()-z,1),'s')
