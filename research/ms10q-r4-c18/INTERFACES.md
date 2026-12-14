# C18 → C23, C7, C8, C22 · R4

morphospace/r4/attribution.py assign(plan, surface, sample) returns
positions, indices, face_parts, colors, attachments, sharp_edges as in C23
462913bb. sample((x,y,z)) returns (distance_m, original_part_id).
Attachments carry child, parent and boundary (implicit closing edge,
directed on child). Call before mesh.finish and before UV. Do not recover
slots from ID prefixes. Use the original snapshot mapping for E2.
Failure raises ValueError. Inputs stay untouched.
