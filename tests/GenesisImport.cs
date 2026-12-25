using System;
using System.Linq;
using UnityEditor;
using UnityEngine;

public static class GenesisImport {
    public static void Check() {
        foreach (var role in new[] {"producer-0", "grazer-0", "predator-0", "locked-grazer-0", "locked-predator-0"}) {
            var path = "Assets/" + role + ".glb";
            AssetDatabase.ImportAsset(path, ImportAssetOptions.ForceSynchronousImport);
            var prefab = AssetDatabase.LoadAssetAtPath<GameObject>(path);
            if (!prefab) throw new Exception("Missing prefab " + role);
            var parts = prefab.GetComponentsInChildren<Renderer>(true);
            var skins = prefab.GetComponentsInChildren<SkinnedMeshRenderer>(true);
            var animations = AssetDatabase.LoadAllAssetsAtPath(path).OfType<AnimationClip>().Where(c => c.length > 0).ToArray();
            var clips = animations.Select(c => c.name).ToArray();
            Debug.Log($"GENESIS import {role} renderers={parts.Length} skins={skins.Length} clips={string.Join(",",clips)}");
            if (parts.Length==0 || parts.Any(p=>p.sharedMaterials.Length==0 || p.sharedMaterials.Any(m=>!m))) throw new Exception("Missing materials " + role);
            if (role=="producer-0") {
                if (skins.Length>0 || clips.Length>0) throw new Exception("Plant animated");
            } else if (skins.Length==0 || skins.Any(s=>!s.sharedMesh || s.bones.Length==0 || s.bones.Any(b=>!b)) ||
                       !new[]{"Walk","WalkRootMotion","Idle"}.All(c=>clips.Contains(c)))
                throw new Exception("Missing skeleton or clips " + role);
            if (skins.Length > 0) {
                var obj = UnityEngine.Object.Instantiate(prefab);
                try {
                    var walk = animations.Single(c => c.name == "Walk");
                    var bones = obj.GetComponentsInChildren<SkinnedMeshRenderer>(true).SelectMany(s => s.bones).ToArray();
                    walk.SampleAnimation(obj, 0);
                    var rest = bones.Select(b => b.localRotation).ToArray();
                    walk.SampleAnimation(obj, walk.length * .4f);
                    if (!bones.Where((b, i) => Quaternion.Angle(rest[i], b.localRotation) > .1f).Any())
                        throw new Exception("No bone motion in Walk " + role);
                } finally {
                    UnityEngine.Object.DestroyImmediate(obj);
                }
            }
        }
        Debug.Log("GENESIS import OK");
    }
}
