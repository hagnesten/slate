const comp = app.project.items.addComp("Bounce", 800, 600, 1, 3, 30);
slate.layer_add_shape({ name: "Ball", shape: "ellipse", width: 80, color: "#e6c34a" });

const ball = comp.layer("Ball");
const ground = 520;
let drop = 400.0;
let at = 0.0;

function fallTime(bounce) {
  return 0.25 * (1 - bounce * 0.15);
}

for (let bounce = 0; bounce < 5; bounce++) {
  ball.position.setValueAtTime(at, [400, ground - drop]);
  at += fallTime(bounce);
  ball.position.setValueAtTime(at, [400, ground]);
  at += fallTime(bounce);
  drop *= 0.55;
}

console.log("last key at", at);