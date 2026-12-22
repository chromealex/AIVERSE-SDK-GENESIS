// Models of the walk (diorama.js), the last scene of the site on three.js: it leaves together with that scene.
import {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';
import {MeshoptDecoder} from 'three/addons/libs/meshopt_decoder.module.js';

const files=new Map(),loader=new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);
export const load=u=>{if(!files.has(u))files.set(u,loader.loadAsync(u));return files.get(u);};
