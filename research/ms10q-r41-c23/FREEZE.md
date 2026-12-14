# C23 R4.1 · candidate before real measurements

Base 804d1c000cb5558a358d952dff3ab2ce5443309e.
Original freeze 35cca8e9a265993a49dbd00c06dfd8561cc1a9f1, including
17 verified paths. Original entry and trial.cases source
de882ba9f2a9c6991e022481ab760a46121b5694. SDK owner modules, tests
and gates 8558f9816f8e20aeef382d0cc75a3305467a0c5e.
E2 641b3118db33c9d6ef857d6044f8b5905276d420.
S1.1 c447e308e51bc03855e5ff85c622729d30e8c68c.
Protocol 6b7a801ac564ffe65ec90ff69ef4e0775548a0ef.
Candidate and driver ec5ac98b4d31b9bdbfe4378d46efd68fd245f6f9.

Use sh research/ms10q-r41-c23/run.sh frozen on Python 3.10.22.
Two processes with PYTHONHASHSEED 1 and 2, same exact trial.cases()
as R4 on both seeds, six jobs, 109 parent links with R4 witness replay.
Inputs from the unmodified archived E2 schedule, reflected midpoint
and endpoint digests checked. No substituting jobs, modules or probes.
Only five replacement files. C6 signed proxy unchanged, no optional
interval extension or additional geometric authority. Strict negative
values refer to the binary64 field. C12 seed order as in a49a5347.
No native claims. Synthetic replay matched before freeze.

## Replacement files (Git commit and SHA256)
- morphospace/r4/attribution.py bc6a8ea2f2b2fd27915d9bd5008abb814b490725 fab6b9419c82fa8a1fc98eb10d844b24102950bcb6adb822cea908b6d6d63c15
- morphospace/r4/contacts.py 34d7d4ffd438eae62f904fa209878eb396064c9b 4ff89a3c54979fd22a36ff8c90285983f82157d45924d37050e8b6c8663b88a6
- morphospace/r4/extract.py 0f0e564bb5a19f90acc805c68fcc3be5ca968541 612107075aebe39553e28b95337c4490a90349f1e5ded6ba660d18745f67bae6
- morphospace/r4/refine.py afcb89c9c0d4eb67274864f8ed5f16acf065d85e 1ebf168079ea83655c05df56bebd860cc46d8d643eb6c79c8be5c29d336eab15
- morphospace/r4/union.py faf202f1617e9cdbff60a20873ebebb574fce68f 96896b7b458b16b938279217913331ef474d4a6c548f536eee4215408550cff6

## C23 files (SHA256)

- research/ms10q-r41-c23/probe.py 04aec948491de89f2cdc949bec6c4fa1f610e803aa3585bc06c6181ee19a54fd
- research/ms10q-r41-c23/stage.py 33a6f67e3c57124731b46ee34828431e7523b7528f0e9af8d4034ce3e77d27ad
- research/ms10q-r41-c23/synthetic.py c0625bb7747e5335066d16eb50a88d93d1c133c099099459bae11944484212b2
- research/ms10q-r41-c23/pins.json e81212c9c73cfebf1bb9b80a6bf4af7d6d5b1009213778ba61427807aeeb9d34
- research/ms10q-r41-c23/run.sh 9cd9426850dcfde931cd3006084a53a25eb5c669b4291f2000c2bd810789401c
