const comp = app.project.items.addComp("Grid", 1280, 720, 1, 4, 30);
const colors = ["#e6c34a", "#c04848", "#38a070", "#3878c0"];

for (let row = 0; row < 3; row++) {
  for (let column = 0; column < 4; column++) {
    const n = row * 4 + column;
    const x = 220 + column * 280;
    const y = 160 + row * 200;
    const made = slate.layer_add_shape({ name: `Cell ${n}`, shape: "rectangle", width: 200, height: 120, roundness: 12, color: colors[column] });
    const cell = comp.layer(made.name);

    cell.position.setValuesAtTimes([0, 0.5 + n * 0.1], [[x, -100], [x, y]]);
  }
}