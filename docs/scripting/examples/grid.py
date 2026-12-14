import slate

slate.comp_create(name="Grid", width=1280, height=720, duration=4, rate=30)

colors = ["#e6c34a", "#c04848", "#38a070", "#3878c0"]

for row in range(3):
    for column in range(4):
        n = row * 4 + column
        x = 220 + column * 280
        y = 160 + row * 200
        made = slate.layer_add_shape(name=f"Cell {n}", shape="rectangle", width=200, height=120, roundness=12, color=colors[column])

        slate.key_add(layer=made["name"], property="position", time=0, value=[x, -100])
        slate.key_add(layer=made["name"], property="position", time=0.5 + n * 0.1, value=[x, y])