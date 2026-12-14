const comp = app.project.items.addComp("Titles", 1920, 1080, 1, 6, 24);
comp.layers.addSolid([22 / 255, 24 / 255, 29 / 255], "Background");

const lines = ["Slate", "Scripts", "Everywhere"];

lines.forEach((line, i) => {
  const made = slate.layer_add_text({ name: `Title ${i + 1}`, text: line, size: 96, color: "#ffffff" });
  const title = comp.layer(made.name);

  title.position.setValueAtTime(0, [960, 340 + i * 200]);
  title.opacity.setValueAtTime(i, 0);
  title.opacity.setValueAtTime(i + 0.5, 100);
});

console.log("made", lines.length, "titles");