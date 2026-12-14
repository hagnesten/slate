import slate

data = [
    {"day": "Mon", "sales": 12},
    {"day": "Tue", "sales": 19},
    {"day": "Wed", "sales": 7},
    {"day": "Thu", "sales": 15},
    {"day": "Fri", "sales": 22},
]

slate.comp_create(name="Chart", width=1280, height=720, duration=5, rate=30)
slate.layer_add_solid(name="Paper", color="#f2efe8")

best = max(data, key=lambda item: item["sales"])

for i, item in enumerate(data):
    tall = item["sales"] * 20
    x = 240 + i * 200
    color = "#c04848" if item is best else "#3878c0"
    bar = slate.layer_add_shape(name=item["day"], shape="rectangle", width=120, height=tall, color=color)

    slate.key_add(layer=bar["name"], property="position", time=0, value=[x, 900])
    slate.key_add(layer=bar["name"], property="position", time=1 + i * 0.2, value=[x, 620 - tall // 2])
    slate.layer_add_text(name=item["day"] + " label", text=item["day"], size=32, color="#202020")
    slate.property_set(layer=item["day"] + " label", property="position", value=[x, 660])

print("best day:", best["day"])