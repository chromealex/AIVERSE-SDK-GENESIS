Made in Blender by `tools/blender`; do not edit by hand.

    pip install bpy numpy pillow scipy
    python tools/blender/surfaces.py /tmp/surfaces && cp /tmp/surfaces/*.jpg examples/scene/kit/
    python tools/blender/kit.py /tmp/surfaces examples/scene/kit/kit.glb
    python tools/blender/plants.py /tmp/plants --web /tmp/plants/web
    python tools/blender/trees.py /tmp/plants/web examples/scene/kit
