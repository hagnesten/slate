import slate

slate.comp_create(name="Bars", width=1918, height=1080, duration=5, rate=25)

colors = ["#c0c0c0", "#c0c000", "#00c0c0", "#00c000", "#c000c0", "#c00000", "#0000c0"]
wide = 274

for i, color in enumerate(colors):
    made = slate.layer_add_solid(name=f"Bar {i + 1}", color=color, width=wide, height=1080)

    slate.property_set(layer=made["name"], property="position", value=[wide // 2 + i * wide, 540])