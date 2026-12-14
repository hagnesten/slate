const comp = app.project.items.addComp("Bars", 1918, 1080, 1, 5, 25);
const c = 192 / 255;
const colors = [[c, c, c], [c, c, 0], [0, c, c], [0, c, 0], [c, 0, c], [c, 0, 0], [0, 0, c]];
const wide = 274;

colors.forEach((color, i) => {
  const bar = comp.layers.addSolid(color, `Bar ${i + 1}`, wide, 1080);

  bar.property("Position").setValue([wide / 2 + i * wide, 540]);
});