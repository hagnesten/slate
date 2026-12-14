import slate

layer = args.get("layer") or slate.layer_list()["layers"][0]["name"]
color = args.get("color") or "#ff3cac"
size = float(args.get("size") or 30)

slate.effect_add(layer=layer, effect="fill", color=color)
slate.effect_add(layer=layer, effect="glow", threshold=0.2, radius=size, intensity=1.5)
slate.effect_add(layer=layer, effect="glow", threshold=0.2, radius=size * 3, intensity=0.8)

print(f"{layer} now glows {color}")