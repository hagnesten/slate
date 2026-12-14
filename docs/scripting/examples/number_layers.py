import slate

slate.comp_create(name="Numbered", width=640, height=360, duration=2, rate=24)

for i in range(5):
    slate.layer_add_solid(name=f"Solid {i}", color="#404040", width=100 + i * 20, height=60)

layers = slate.layer_list()["layers"]

for layer in layers:
    slate.layer_rename(layer=layer["index"], name=f"Layer {layer['index']} of {len(layers)}")

for each in slate.layer_list()["layers"]:
    print(each["name"])