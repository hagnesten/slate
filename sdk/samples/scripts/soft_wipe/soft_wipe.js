const comp = app.project.activeItem;
const layer = args.layer || comp.layer(1).name;
const seconds = Number(args.seconds || 1);
const angle = Number(args.angle || 30);
const start = comp.time;

slate.effect_add({ layer, effect: "linear_wipe", progress: 100, angle, feather: 80 });
slate.key_add({ layer, effect: "linear_wipe", property: "progress", time: start, value: 100, ease: "ease" });
slate.key_add({ layer, effect: "linear_wipe", property: "progress", time: start + seconds, value: 0, ease: "ease" });

console.log(`${layer} wipes in over ${seconds} s`);