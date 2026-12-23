cd /tmp/claude-0/s/338965445000/scratchpad/ft
export ONEDNN_PRIMITIVE_CACHE_CAPACITY=128 MALLOC_CONF="background_thread:true,dirty_decay_ms:5000,muzzy_decay_ms:5000,thp:always,narenas:2"
run(){ for t in 1 2 3; do [ -f $3.npz ] && break; LD_PRELOAD=/usr/lib/x86_64-linux-gnu/libjemalloc.so.2 v/bin/python train.py $1 $2 $3 $4 $5 >> $3.log 2>&1; done; [ -f $3.npz ] && rm -f $3.ck; }
run zh TRAIN.zh zh1 2 3e-5 && ./dec.sh zh zh1.npz zh1 > zh1.dec
run en TRAIN.en en1 3 3e-5 && ./dec.sh en en1.npz en1 > en1.dec
