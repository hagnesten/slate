const data = [
  { day: "Mon", sales: 12 },
  { day: "Tue", sales: 19 },
  { day: "Wed", sales: 7 },
  { day: "Thu", sales: 15 },
  { day: "Fri", sales: 22 },
];

const comp = app.project.items.addComp("Chart", 1280, 720, 1, 5, 30);
comp.layers.addSolid([242 / 255, 239 / 255, 232 / 255], "Paper");

const best = data.reduce((top, item) => (item.sales > top.sales ? item : top));

data.forEach((item, i) => {
  const tall = item.sales * 20;
  const x = 240 + i * 200;
  const color = item === best ? "#c04848" : "#3878c0";
  const bar = comp.layer(slate.layer_add_shape({ name: item.day, shape: "rectangle", width: 120, height: tall, color }).name);

  bar.position.setValueAtTime(0, [x, 900]);
  bar.position.setValueAtTime(1 + i * 0.2, [x, 620 - tall / 2]);

  const label = comp.layer(slate.layer_add_text({ name: `${item.day} label`, text: item.day, size: 32, color: "#202020" }).name);
  label.property("Position").setValue([x, 660]);
});

console.log("best day:", best.day);