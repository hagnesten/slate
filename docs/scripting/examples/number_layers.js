const comp = app.project.items.addComp("Numbered", 640, 360, 1, 2, 24);

for (let i = 0; i < 5; i++) {
  comp.layers.addSolid([64 / 255, 64 / 255, 64 / 255], `Solid ${i}`, 100 + i * 20, 60);
}

const count = comp.numLayers;

for (let i = 1; i <= count; i++) {
  comp.layer(i).name = `Layer ${i} of ${count}`;
}

for (let i = 1; i <= count; i++) {
  $.writeln(comp.layer(i).name);
}