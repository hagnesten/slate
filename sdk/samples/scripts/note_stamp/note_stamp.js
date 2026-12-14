const count = slate.layer_list().layers.filter(each => each.name.startsWith("Note") && !each.name.endsWith("line")).length;
const name = "Note " + (count + 1);
const x = Number(args.start_x);
const y = Number(args.start_y);
const size = Math.round(args.height * 0.04);

slate.layer_add_text({name: name, text: "Note", size: size, color: "#ffffff"});
slate.property_set({layer: name, property: "position", value: [x, y]});

const dx = Number(args.x) - x;
const dy = Number(args.y) - y;
const length = Math.hypot(dx, dy);

if (length > size) {
	const gap = size * 0.9;
	const across = length - gap;

	slate.layer_add_shape({name: name + " line", shape: "rectangle", width: Math.round(across), height: 4, color: "#ffffff"});
	slate.property_set({layer: name + " line", property: "position", value: [x + dx / length * (gap + across / 2), y + dy / length * (gap + across / 2)]});
	slate.property_set({layer: name + " line", property: "rotation", value: Math.atan2(dy, dx) * 180 / Math.PI});
}

console.log("dropped", name);