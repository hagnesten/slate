import slate

slate.comp_create(name="Titles", width=1920, height=1080, duration=6, rate=24)
slate.layer_add_solid(name="Background", color="#16181d")

lines = ["Slate", "Scripts", "Everywhere"]

for i, line in enumerate(lines):
    made = slate.layer_add_text(name=f"Title {i + 1}", text=line, size=96, color="#ffffff")

    slate.key_add(layer=made["name"], property="position", time=0, value=[960, 340 + i * 200])
    slate.key_add(layer=made["name"], property="opacity", time=i, value=0)
    slate.key_add(layer=made["name"], property="opacity", time=i + 0.5, value=100)

print("made", len(lines), "titles")