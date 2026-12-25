# overlay.sh NAME PORT : delta of the present build over t10
N=$1; P=$2; cd /tmp; rm -rf d-$N $N; mkdir d-$N; cp -r t10 $N; python3 -I delta.py /home/claude/buildf/out world/ /tmp/t10 /tmp/d-$N | tail -1; rm -rf d-$N/world/walk d-$N/world/landmarks; node br.js $(find d-$N -name '*.wasm'); cp -r d-m11/atlas d-$N/; cp /home/claude/fix/examples/site/{universe,scene,sound}.js d-$N/; cp -r d-$N/. $N/
setsid nohup node /tmp/t8/serve-trial.mjs $P /tmp/$N /home/claude/gh FETCH_HEAD >/tmp/srv$P.log 2>&1 &
sleep 1
