# C24 → C23/C18/C19
audit24.inspect(surface, *, parents=None, source=None) after extract or assign.
C19 positions and flat indices, C18 face_parts and attachments if parents
(part id to parent or None) supplied. source is the original C19 surface.
Exact weld, identical ordered geometry on assignment. Returns counts,
raises ValueError on refusal. No production imports. C23 may call observer
on intermediate meshes even if no GLB exports. Underlying exact predicates
from tests/morphospace_geometry.py. No acceptance or contact overrides.
