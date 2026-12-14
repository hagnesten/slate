import slate

slate.comp_create(name="Bounce", width=800, height=600, duration=3, rate=30)
slate.layer_add_shape(name="Ball", shape="ellipse", width=80, color="#e6c34a")

ground = 520
drop = 400.0
at = 0.0

def fall_time(bounce):
    return 0.25 * (1 - bounce * 0.15)

for bounce in range(5):
    slate.key_add(layer="Ball", property="position", time=at, value=[400, ground - drop])
    at += fall_time(bounce)
    slate.key_add(layer="Ball", property="position", time=at, value=[400, ground])
    at += fall_time(bounce)
    drop *= 0.55

print("last key at", at)